/* lintc checker: dimension, shape and frame rules. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "lintc.h"
#include "kernels.h"

Sym syms[MAX_SYMS];
int nsyms;

Sym *find_sym(const char *name)
{
    for (int i = 0; i < nsyms; i++)
        if (!strcmp(syms[i].name, name)) return &syms[i];
    return NULL;
}

char *type_str(const Type *t, char *buf, size_t n)
{
    char d[384];
    snprintf(buf, n, "[%dx%d] %s @%s", t->r, t->c, dim_str(t->d, d, sizeof d), frame_str(t->frame));
    return buf;
}

static int is_free_scalar(const Type *t) { return t->r == 1 && t->c == 1 && t->frame == F_NONE; }
static int frame_eq(int a, int b) { return a == b && a != F_UNKNOWN; } /* '?' never equals '?' */

static void check_exponents(int line, bool ok)
{
    if (!ok) die(line, "rational dimension exponent out of range");
}

static void need_same(Node *n, const char *op, const Type *a, const Type *b, int dims, int frame)
{
    char x[512], y[512];
    if (a->r != b->r || a->c != b->c)
        die(n->line, "shape mismatch in %s: %s vs %s", op, type_str(a, x, sizeof x), type_str(b, y, sizeof y));
    if (dims && !rdim_equal(a->d, b->d))
        die(n->line, "dimension mismatch in %s: %s vs %s", op, type_str(a, x, sizeof x), type_str(b, y, sizeof y));
    if (frame && !frame_eq(a->frame, b->frame))
        die(n->line, "frame mismatch in %s: %s vs %s%s", op, type_str(a, x, sizeof x), type_str(b, y, sizeof y),
            a->frame == F_UNKNOWN || b->frame == F_UNKNOWN ? "; assert a frame with '@frame'" : "");
}

static void arity(Node *n, int k)
{
    if (n->nk != k) die(n->line, "%s() takes %d argument%s, got %d", n->name, k, k == 1 ? "" : "s", n->nk);
}

/* Elementwise sqrt/sin/cos are not rotation-covariant, so they take frame-free values only. */
static void need_frame_free(Node *n, const Type *a)
{
    char x[512];
    if (a->frame != F_NONE) die(n->line, "%s() needs a frame-free argument, got %s", n->name, type_str(a, x, sizeof x));
}

static void check_call(Node *n, Type *t, const Type *a, const Type *b)
{
    const char *f = n->name;
    char x[512];
    if (!strcmp(f, "read")) { /* RxC dimensionless values from stdin; F2: frame none */
        arity(n, 2);
        for (int i = 0; i < 2; i++) {
            double v = n->kids[i]->kind == N_NUM ? n->kids[i]->num : -1;
            if (v < 1 || !n->kids[i]->ival) die(n->line, "read(R, C) needs positive integer literals");
        }
        if (n->kids[0]->num * n->kids[1]->num > MAX_ELEMS)
            die(n->line, "read(): more than %d elements (static storage bound)", MAX_ELEMS);
        t->r = (int)n->kids[0]->num;
        t->c = (int)n->kids[1]->num;
    } else if (!strcmp(f, "diff")) { /* row differences keep d and f */
        arity(n, 1);
        if (a->r < 2) die(n->line, "diff() needs at least 2 rows, got %s", type_str(a, x, sizeof x));
        *t = *a;
        t->r--;
    } else if (!strcmp(f, "norm")) { /* row-wise, result none */
        arity(n, 1);
        t->d = a->d;
        t->r = a->r;
    } else if (!strcmp(f, "dot") || !strcmp(f, "cross") || !strcmp(f, "angle")) {
        arity(n, 2);
        need_same(n, f, a, b, 0, 1); /* dimensions may differ, frames may not */
        if (strcmp(f, "dot") && a->c != 3) die(n->line, "%s() needs rows of 3 components, got %s", f, type_str(a, x, sizeof x));
        t->r = a->r;
        if (strcmp(f, "angle")) {
            check_exponents(n->line, rdim_add(a->d, b->d, &t->d)); /* d1 + d2 */
            if (!strcmp(f, "cross")) { t->c = 3; t->frame = a->frame; }
        }
    } else if (!strcmp(f, "sqrt")) {
        arity(n, 1);
        need_frame_free(n, a);
        *t = *a;
        check_exponents(n->line, rdim_scale(a->d, (Rational){1, 2}, &t->d));
    } else if (!strcmp(f, "sin") || !strcmp(f, "cos")) {
        arity(n, 1);
        need_frame_free(n, a);
        if (!rdim_equal(a->d, rdim_zero())) die(n->line, "%s() needs a dimensionless argument (radians), got %s", f, type_str(a, x, sizeof x));
        *t = *a;
    } else {
        die(n->line, "unknown function '%s'", f);
    }
}

static int endpoint(Node *n)
{
    int frame = n->kind == N_VAR ? find_frame(n->name) : F_UNKNOWN;
    if (frame < 0) die(n->line, "expected a declared frame name");
    return frame;
}

/* Resolve the two explicit frame arguments before lowering to numeric AST nodes. */
static void check_transform(Node *n, bool application)
{
    arity(n, application ? 4 : 3);
    int source = endpoint(n->kids[0]);
    int destination = endpoint(n->kids[1]);
    Node *map = n->kids[2];
    check(map);
    if (map->t.is_tensor) die(n->line, "tensor cannot serve as a transform");
    if (!application) {
        bool quat = !strcmp(n->name, "rotation_quat");
        if (quat) {
            if (map->t.is_transform || map->t.frame != F_NONE || map->t.r != 1 ||
                map->t.c != 4 || !rdim_equal(map->t.d, rdim_zero()))
                die(n->line, "rotation_quat requires a frame-free dimensionless 1x4 row");
            if (map->kind == N_MAT && !unit_quaternion(map->vals))
                die(n->line, "rotation_quat requires a unit quaternion");
        } else if (map->t.is_transform || map->t.frame != F_NONE || map->t.r != map->t.c ||
            map->t.r < 2 || !rdim_equal(map->t.d, rdim_zero()))
            die(n->line, "transform requires a frame-free dimensionless square matrix of size >= 2");
        n->t = map->t;
        n->t.is_transform = true;
        n->t.is_rotation = quat;
        n->t.source = source;
        n->t.destination = destination;
        n->kind = quat ? N_QUAT : N_TRANSFORM;
        if (quat) n->t.r = n->t.c = 3;
        n->kids[0] = map;
        n->nk = 1;
        return;
    }
    Node *value = n->kids[3];
    check(value);
    if (!map->t.is_transform || map->t.source != source || map->t.destination != destination)
        die(n->line, "transform endpoints disagree with explicit application");
    bool tensor = !strcmp(n->name, "transform_tensor");
    if (tensor && !map->t.is_rotation) die(n->line, "tensor frame change requires a quaternion rotation");
    if (value->t.is_tensor != tensor) die(n->line, "wrong operand kind for frame change");
    if (value->t.is_transform || value->t.frame != source)
        die(n->line, "input frame disagrees with transform source");
    if (value->t.c != map->t.r) die(n->line, "transform input shape mismatch");
    n->t = value->t;
    n->t.frame = destination;
    n->kind = tensor ? N_TENSOR_ROTATE : N_BIN;
    n->op = '@';
    n->kids[0] = value;
    n->kids[1] = map;
    n->nk = 2;
}

void check(Node *n)
{
    if (n->kind == N_CALL && !strcmp(n->name, "tensor2")) {
        arity(n, 2);
        int frame = endpoint(n->kids[0]);
        Node *matrix = n->kids[1];
        check(matrix);
        Type t = matrix->t;
        if (t.is_tensor || t.is_transform || t.frame != F_NONE || t.r != 3 || t.c != 3)
            die(n->line, "tensor2 requires a frame-free 3x3 component matrix");
        n->t = t;
        n->t.is_tensor = true;
        n->t.frame = frame;
        n->kind = N_RETAG;
        n->kids[0] = matrix;
        n->nk = 1;
        return;
    }
    if (n->kind == N_CALL && !strcmp(n->name, "tensor_apply")) {
        arity(n, 3);
        int frame = endpoint(n->kids[0]);
        Node *tensor = n->kids[1], *value = n->kids[2];
        check(tensor);
        check(value);
        if (!tensor->t.is_tensor || value->t.is_tensor || value->t.is_transform ||
            value->t.c != 3 || tensor->t.frame != frame || value->t.frame != frame)
            die(n->line, "tensor_apply requires a tensor and vector rows in the named frame");
        n->t = value->t;
        check_exponents(n->line, rdim_add(value->t.d, tensor->t.d, &n->t.d));
        n->kind = N_BIN;
        n->op = '@';
        n->kids[0] = value;
        n->kids[1] = tensor;
        n->nk = 2;
        return;
    }
    if (n->kind == N_CALL && (!strcmp(n->name, "rotation_quat") || !strcmp(n->name, "transform_tensor") || !strcmp(n->name, "transform") || !strcmp(n->name, "apply"))) {
        check_transform(n, !strcmp(n->name, "apply") || !strcmp(n->name, "transform_tensor"));
        return;
    }
    if (!(n->kind == N_CALL && !strcmp(n->name, "read")))
        for (int i = 0; i < n->nk; i++) check(n->kids[i]);
    for (int i = 0; i < n->nk; i++)
        if (n->kids[i]->t.is_tensor) die(n->line, "use explicit tensor operations");
        else if (n->kids[i]->t.is_transform) die(n->line, "typed transform requires explicit apply");
    Type *t = &n->t;
    const Type *a = n->nk > 0 ? &n->kids[0]->t : NULL;
    const Type *b = n->nk > 1 ? &n->kids[1]->t : NULL;
    char x[512], y[512];
    *t = (Type){.r = 1, .c = 1, .d = rdim_zero(), .frame = F_NONE};
    switch (n->kind) {
    case N_NUM: break;
    case N_VAR: {
        Sym *s = find_sym(n->name);
        if (s) { *t = s->e->t; break; }
        const Unit *u = find_unit(n->name);
        if (!u) die(n->line, "unknown name '%s'", n->name);
        if (u->axis >= 0) t->d.exponent[u->axis].numerator = 1;
        break;
    }
    case N_MAT: t->r = n->rows; t->c = n->cols; break;
    case N_NEG: *t = *a; break; /* additive inverse */
    case N_INDEX:
        /* X[i] selects sample row i; it keeps the series' frame (not F10 component access) */
        if (n->ival >= a->r) die(n->line, "row index %d out of range for %s", n->ival, type_str(a, x, sizeof x));
        *t = *a;
        t->r = 1;
        break;
    case N_POW:
        if (a->r != 1 || a->c != 1) die(n->line, "'^' applies to scalars only, got %s", type_str(a, x, sizeof x));
        *t = *a;
        check_exponents(n->line, rdim_scale(a->d, (Rational){n->ival, 1}, &t->d));
        break;
    case N_RETAG: {
        if (a->r == 1 && a->c == 1) die(n->line, "a scalar cannot carry a coordinate frame");
        int g = find_frame(n->name);
        if (g == F_UNKNOWN) die(n->line, "undeclared frame '%s' (declare it with 'frame %s')", n->name, n->name);
        if (a->frame >= 0 && a->frame != g)
            die(n->line, "cannot retag frame '%s' as '%s'; only none or ? may be retagged", frame_str(a->frame), n->name);
        *t = *a;
        t->frame = g;
        break;
    }
    case N_BIN:
        switch (n->op) {
        case '+': case '-':
            need_same(n, n->op == '+' ? "'+'" : "'-'", a, b, 1, 1);
            *t = *a;
            break;
        case '*':
            if (is_free_scalar(a)) { *t = *b; check_exponents(n->line, rdim_add(a->d, b->d, &t->d)); }
            else if (is_free_scalar(b)) { *t = *a; check_exponents(n->line, rdim_add(a->d, b->d, &t->d)); }
            else die(n->line, "'*' needs a frame-free scalar operand, got %s and %s; use '@' for matrix products",
                     type_str(a, x, sizeof x), type_str(b, y, sizeof y));
            break;
        case '/':
            if (!is_free_scalar(b)) die(n->line, "'/' divisor must be a frame-free scalar, got %s", type_str(b, x, sizeof x));
            *t = *a;
            check_exponents(n->line, rdim_subtract(a->d, b->d, &t->d));
            break;
        case '@':
            if (a->c != b->r) die(n->line, "shape mismatch in '@': inner sizes %s and %s differ", type_str(a, x, sizeof x), type_str(b, y, sizeof y));
            if ((double)a->r * b->c > MAX_ELEMS) die(n->line, "'@' result has more than %d elements", MAX_ELEMS);
            t->r = a->r;
            t->c = b->c;
            check_exponents(n->line, rdim_add(a->d, b->d, &t->d));
            if (a->frame != F_NONE || b->frame != F_NONE)
                die(n->line, "framed matrix product requires explicit apply");
            break;
        }
        break;
    case N_CALL:
        check_call(n, t, a, b);
        break;
    }
}
