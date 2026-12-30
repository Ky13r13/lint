/* lintc: Lint -> C compiler. Entry point and C codegen.
 * Pipeline: lexer -> parser -> AST -> dimension/shape/frame checker (parse.c, check.c) -> C (here).
 * Usage: lintc input.lnt [-o out.c]
 * The output file is opened only after the whole program has been checked and generated,
 * so a rejected program never leaves an output file behind.
 * S4: generated C holds plain double arrays only; dimensions and frames are erased.
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lintc.h"

typedef struct { char *s; size_t n, cap; } Buf;
static Buf decl, body;
static int ntmp, uses_read;

static void bstr(Buf *b, const char *s)
{
    size_t k = strlen(s);
    if (b->n + k + 1 > b->cap) {
        b->cap = (b->n + k + 1) * 2;
        b->s = xrealloc(b->s, b->cap);
    }
    memcpy(b->s + b->n, s, k + 1);
    b->n += k;
}

static void bput(Buf *b, const char *fmt, ...)
{
    char small[512];
    va_list ap;
    va_start(ap, fmt);
    int k = vsnprintf(small, sizeof small, fmt, ap);
    va_end(ap);
    if (k < 0) { fprintf(stderr, "lintc: formatting failed\n"); exit(2); }
    if ((size_t)k < sizeof small) { bstr(b, small); return; }
    char *big = xrealloc(NULL, (size_t)k + 1);
    va_start(ap, fmt);
    vsnprintf(big, (size_t)k + 1, fmt, ap);
    va_end(ap);
    bstr(b, big);
    free(big);
}

/* every value lowers to a static double[R*C]; no heap, no runtime tags. */
static void new_arr(Node *n)
{
    snprintf(n->cname, sizeof n->cname, "t%d", ntmp++);
    bput(&decl, "static double %s[%d];\n", n->cname, n->t.r * n->t.c);
}

static void new_const(Node *n, const double *v, int len)
{
    snprintf(n->cname, sizeof n->cname, "t%d", ntmp++);
    bput(&decl, "static double %s[%d] = {", n->cname, len);
    for (int i = 0; i < len; i++) bput(&decl, "%s%.17g", i ? ", " : "", v[i]);
    bstr(&decl, "};\n");
    /* an unused `let k = 2` must not trip -Wunused-variable under -Werror (AC-008);
       const would not help: C's -Wunused-variable also enables -Wunused-const-variable=1 */
    bput(&body, "    (void)%s;\n", n->cname);
}

static void gen_call(Node *n, const char *o, const char *a, const char *b, const Type *ta)
{
    const char *f = n->name;
    int R = n->t.r, C = n->t.c, CA = ta->c;
    if (!strcmp(f, "diff"))
        bput(&body, "    for (int i = 0; i < %d; i++) %s[i] = finite_result(%s[i + %d] - %s[i]);\n", R * C, o, a, C, a);
    else if (!strcmp(f, "norm")) /* nested hypot avoids overflow */
        bput(&body, "    for (int i = 0; i < %d; i++) {\n        double acc = 0.0;\n"
                    "        for (int j = 0; j < %d; j++) acc = hypot(acc, %s[i * %d + j]);\n        %s[i] = finite_result(acc);\n    }\n",
             R, CA, a, CA, o);
    else if (!strcmp(f, "dot"))
        bput(&body, "    for (int i = 0; i < %d; i++) %s[i] = inner_product(%s + i * %d, %s + i * %d, %d, 1);\n",
             R, o, a, CA, b, CA, CA);
    else if (!strcmp(f, "cross"))
        bput(&body, "    for (int i = 0; i < %d; i++) cross3(%s + i * 3, %s + i * 3, %s + i * 3);\n",
             R, a, b, o);
    else if (!strcmp(f, "angle"))
        bput(&body, "    for (int i = 0; i < %d; i++) %s[i] = angle3(%s + i * 3, %s + i * 3);\n",
             R, o, a, b);
    else /* sqrt, sin, cos: elementwise */
        bput(&body, "    for (int i = 0; i < %d; i++) %s[i] = finite_result(%s(%s[i]));\n", R * C, o, f, a);
}

static void gen(Node *n);
static int defer_product_units;

/* Peel one explicit unit annotation from a direct operand. Static checking
 * has already used the original expression's dimension, shape and frame. */
static Node *raw_matrix(Node *operand, double *scale)
{
    if (operand->kind == N_RETAG) return raw_matrix(operand->kids[0], scale);
    if (operand->kind == N_BIN && operand->op == '*') {
        for (int i = 0; i < 2; i++) {
            Node *factor = operand->kids[i];
            const Unit *unit = factor->kind == N_VAR ? find_unit(factor->name) : NULL;
            if (unit) {
                *scale = unit->scale;
                return operand->kids[1-i];
            }
        }
    }
    return operand;
}

/* The checker has already attached the result dimension. SI unit annotations
 * with magnitude one need no arithmetic on finite inputs. A fresh read has
 * no other consumers, so a scaled input can reuse its storage. */
static int gen_unit_product(Node *n)
{
    if (n->kind != N_BIN || n->op != '*') return 0;
    for (int i = 0; i < 2; i++) {
        Node *factor = n->kids[i];
        if (factor->kind != N_VAR) continue;
        const Unit *unit = find_unit(factor->name);
        if (!unit) continue;
        Node *value = n->kids[1 - i];
        if (unit->scale != 1 && !(value->kind == N_CALL && !strcmp(value->name, "read")))
            continue;
        gen(value);
        strcpy(n->cname, value->cname);
        if (unit->scale != 1)
            bput(&body, "    for (int i = 0; i < %d; i++) %s[i] = checked_product(%.17g, %s[i]);\n",
                 n->t.r * n->t.c, n->cname, unit->scale, n->cname);
        return 1;
    }
    return 0;
}

static void gen(Node *n)
{
    if (gen_unit_product(n)) return;
    const Type *t = &n->t;
    int len = t->r * t->c;
    if (n->kind == N_CALL && !strcmp(n->name, "read")) {
        new_arr(n);
        uses_read = 1;
        bput(&body, "    rd(%s, %d);\n", n->cname, len);
        return;
    }
    Node *left = n->nk > 0 ? n->kids[0] : NULL;
    Node *right = n->nk > 1 ? n->kids[1] : NULL;
    double left_scale = 1, right_scale = 1;
    if (defer_product_units && n->kind == N_BIN && n->op == '@') {
        left = raw_matrix(left, &left_scale);
        right = raw_matrix(right, &right_scale);
        gen(left);
        gen(right);
    } else {
        for (int i = 0; i < n->nk; i++) gen(n->kids[i]);
    }
    const char *a = left ? left->cname : NULL;
    const char *b = right ? right->cname : NULL;
    const Type *ta = n->nk > 0 ? &n->kids[0]->t : NULL;
    switch (n->kind) {
    case N_NUM: new_const(n, &n->num, 1); return;
    case N_MAT: new_const(n, n->vals, n->nv); return;
    case N_VAR: {
        Sym *s = find_sym(n->name);
        if (s) { strcpy(n->cname, s->e->cname); return; }
        double scale = find_unit(n->name)->scale; /* SI normalization at the literal site */
        new_const(n, &scale, 1);
        return;
    }
    case N_TENSOR_ROTATE:
        new_arr(n);
        bput(&body, "    rotate_tensor(%s, %s, %s);\n", a, b, n->cname);
        return;
    case N_QUAT:
        new_arr(n);
        bput(&body, "    quaternion_matrix(%s, %s);\n", a, n->cname);
        return;
    case N_TRANSFORM:
    case N_RETAG: strcpy(n->cname, a); return; /* frames are erased */
    }
    new_arr(n);
    const char *o = n->cname;
    switch (n->kind) {
    case N_NEG:
        bput(&body, "    for (int i = 0; i < %d; i++) %s[i] = -%s[i];\n", len, o, a);
        break;
    case N_INDEX:
        bput(&body, "    for (int j = 0; j < %d; j++) %s[j] = %s[%d + j];\n", t->c, o, a, n->ival * t->c);
        break;
    case N_POW:
        bput(&body, "    %s[0] = integer_power(%s[0], %d);\n", o, a, n->ival);
        break;
    case N_BIN:
        switch (n->op) {
        case '+': case '-':
            bput(&body, "    for (int i = 0; i < %d; i++) %s[i] = finite_result(%s[i] %c %s[i]);\n", len, o, a, n->op, b);
            break;
        case '*': { /* same operand choice as the checker */
            int a_scalar = ta->r == 1 && ta->c == 1 && ta->frame == F_NONE;
            bput(&body, "    for (int i = 0; i < %d; i++) %s[i] = checked_product(%s[0], %s[i]);\n", len, o, a_scalar ? a : b, a_scalar ? b : a);
            break;
        }
        case '/':
            bput(&body, "    for (int i = 0; i < %d; i++) %s[i] = checked_quotient(%s[i], %s[0]);\n", len, o, a, b);
            break;
        case '@': { /* compile-time bounds; the inner loop has a constant trip count */
            int K = ta->c, C = t->c;
            if ((t->r >= 128 || (t->r >= 32 && C >= 512 && K >= 384)) && C >= 128 && K >= 128 && K <= 1024) {
                bput(&body, "    { double column[%d];\n"
                            "      packed_matrix_product(%s, %s, %s, %d, %d, %d, column); }\n",
                     K, a, b, o, t->r, K, C);
            } else {
            bput(&body, "    for (int i = 0; i < %d; i++)\n        for (int j = 0; j < %d; j++) {\n"
                        "            %s[i * %d + j] = inner_product(%s + i * %d, %s + j, %d, %d);\n        }\n",
                 t->r, C, o, C, a, K, b, K, C);
            }
            double scale = left_scale * right_scale;
            if (scale != 1)
                bput(&body, "    for (int i = 0; i < %d; i++) %s[i] = checked_product(%s[i], %.17g);\n",
                     len, o, o, scale);
            break;
        }
        }
        break;
    case N_CALL:
        gen_call(n, o, a, b, ta);
        break;
    }
}

static void gen_print(const Stmt *s)
{
    const Node *e = find_sym(s->name)->e;
    const Type *t = &e->t;
    char d[384];
    if (t->is_tensor)
        bput(&body, "    puts(\"%s [3x3] tensor %s @%s\");\n", s->name, dim_str(t->d, d, sizeof d), frame_str(t->frame));
    else if (t->is_transform)
        bput(&body, "    puts(\"%s [%dx%d] transform %s -> %s\");\n", s->name, t->r, t->c,
             frame_str(t->source), frame_str(t->destination));
    else
        bput(&body, "    puts(\"%s [%dx%d] %s%s%s\");\n", s->name, t->r, t->c, dim_str(t->d, d, sizeof d),
         t->frame == F_NONE ? "" : " @", t->frame == F_NONE ? "" : frame_str(t->frame));
    bput(&body, "    for (int i = 0; i < %d; i++) {\n        fputs(\" \", stdout);\n"
                "        for (int j = 0; j < %d; j++) printf(\" %%g\", %s[i * %d + j]);\n"
                "        putchar('\\n');\n    }\n",
         t->r, t->c, e->cname, t->c);
}

static char *slurp(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    size_t n = 0, cap = 4096;
    char *s = xrealloc(NULL, cap);
    size_t k;
    while ((k = fread(s + n, 1, cap - n - 1, f)) > 0) {
        n += k;
        if (cap - n - 1 == 0) s = xrealloc(s, cap *= 2);
    }
    fclose(f);
    s[n] = 0;
    return s;
}

int main(int argc, char **argv)
{
    const char *in = NULL, *out = NULL;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--defer-product-units")) defer_product_units = 1;
        else if (!strcmp(argv[i], "-o") && i + 1 < argc) out = argv[++i];
        else if (!in) in = argv[i];
        else in = NULL, i = argc;
    }
    if (!in) { fprintf(stderr, "usage: lintc [--defer-product-units] input.lnt [-o out.c]\n"); return 2; }
    char *text = slurp(in);
    if (!text) { fprintf(stderr, "lintc: error: cannot read %s\n", in); return 2; }
    src_name = in;

    int ns;
    Stmt *st = parse_program(text, &ns);
    for (int i = 0; i < ns; i++) {
        if (st[i].kind == S_LET) gen(st[i].e);
        else if (st[i].kind == S_PRINT) gen_print(&st[i]);
    }

    Buf all = {0};
    bstr(&all, "/* generated by lintc; dimensions and frames were checked and erased */\n"
               "#include \"kernels.h\"\n\n");
    if (uses_read)
        bstr(&all, "static void rd(double *x, int n)\n{\n    for (int i = 0; i < n; i++) {\n"
                   "        errno = 0;\n"
                   "        if (scanf(\"%lf\", &x[i]) != 1) numeric_error(\"expected input number\");\n"
                   "        if (errno == ERANGE && x[i] == 0) numeric_error(\"input underflowed to zero\");\n"
                   "        finite_result(x[i]);\n    }\n}\n\n");
    if (decl.s) bstr(&all, decl.s);
    bstr(&all, "\nint main(void)\n{\n");
    if (body.s) bstr(&all, body.s);
    bstr(&all, "    return 0;\n}\n");

    if (!out) { fputs(all.s, stdout); return 0; }
    FILE *f = fopen(out, "w");
    if (!f) { fprintf(stderr, "lintc: error: cannot write %s\n", out); return 2; }
    int bad = fwrite(all.s, 1, all.n, f) != all.n;
    bad |= fclose(f) != 0;
    if (bad) { remove(out); fprintf(stderr, "lintc: error: failed writing %s\n", out); return 2; }
    return 0;
}
