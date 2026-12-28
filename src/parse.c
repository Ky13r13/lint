#include "precision.h"
/* lintc front end: diagnostics, units, frames, lexer, parser, statements. */
#include <ctype.h>
#include <inttypes.h>
#include <limits.h>
#include <errno.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lintc.h"

/* ---------- diagnostics ---------- */
const char *src_name = "<input>";

void die(int line, const char *fmt, ...)
{
    va_list ap;
    fprintf(stderr, "%s:%d: error: ", src_name, line);
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
    exit(1);
}

void *xrealloc(void *p, size_t n)
{
    p = realloc(p, n);
    if (!p) { perror("lintc"); exit(2); }
    return p;
}

/* ---------- units, frames, dimension strings ---------- */
static const char *base_unit[DIMCOUNT] = {
    [MASS]="kg", [LENGTH]="m", [TIME]="s", [CURRENT]="A",
    [TEMPERATURE]="K", [NPARTICLES]="mol", [LUMINTENT]="cd"
};

static const Unit units[] = {
    {"m", LENGTH, 1}, {"s", TIME, 1}, {"kg", MASS, 1},
    {"A", CURRENT, 1}, {"K", TEMPERATURE, 1}, {"mol", NPARTICLES, 1},
    {"cd", LUMINTENT, 1}, {"mm", LENGTH, 0.001}, {"cm", LENGTH, 0.01},
    {"ms", TIME, 0.001}, {"rad", -1, 1}, {"deg", -1, 0.017453292519943295}
};

const Unit *find_unit(const char *name)
{
    for (size_t i = 0; i < sizeof units / sizeof units[0]; i++)
        if (!strcmp(units[i].name, name)) return &units[i];
    return NULL;
}

char frames[MAX_FRAMES][NAME_LEN];
int nframes;

int find_frame(const char *name)
{
    for (int i = 0; i < nframes; i++)
        if (!strcmp(frames[i], name)) return i;
    return F_UNKNOWN;
}

const char *frame_str(int f)
{
    return f == F_NONE ? "none" : f == F_UNKNOWN ? "?" : frames[f];
}

char *dim_str(RationalDimension d, char *buf, size_t n)
{
    size_t len = 0;
    for (int i = 0; i < DIMCOUNT && len < n; i++) {
        Rational e = d.exponent[i];
        if (!e.numerator) continue;
        char power[64] = "";
        if (e.denominator != 1)
            snprintf(power, sizeof power, "^(%" PRId64 "/%" PRId64 ")", e.numerator, e.denominator);
        else if (e.numerator != 1)
            snprintf(power, sizeof power, "^%" PRId64, e.numerator);
        len += (size_t)snprintf(buf + len, n - len, "%s%s%s", len ? " " : "", base_unit[i], power);
    }
    if (!len) snprintf(buf, n, "1");
    return buf;
}

/* ---------- lexer ---------- */
enum { T_EOF = 256, T_NL, T_NUM, T_ID, T_RETAG, T_MATMUL };
typedef struct { int k; double num; char id[NAME_LEN]; int line; } Tok;
static const char *p;
static int cur_line = 1;
static Tok tok;
static bool integer_token;

static void next(void)
{
    while (*p == ' ' || *p == '\t' || *p == '\r') p++;
    if (*p == '#')
        while (*p && *p != '\n') p++;
    tok.line = cur_line;
    if (!*p) { tok.k = T_EOF; return; }
    if (*p == '\n') { p++; cur_line++; tok.k = T_NL; return; }
    if (isdigit((unsigned char)*p) || (*p == '.' && isdigit((unsigned char)p[1]))) {
        char *e;
        errno = 0;
        tok.num = strtod(p, &e);
        if (!isfinite(tok.num) || (errno == ERANGE && tok.num == 0.0))
            die(cur_line, "numeric literal out of range");
        integer_token = (size_t)(e - p) == strspn(p, "0123456789");
        p = e;
        tok.k = T_NUM;
        return;
    }
    if (isalpha((unsigned char)*p) || *p == '_') {
        int n = 0;
        while (isalnum((unsigned char)*p) || *p == '_') {
            if (n == NAME_LEN - 1) die(cur_line, "identifier too long");
            tok.id[n++] = *p++;
        }
        tok.id[n] = 0;
        tok.k = T_ID;
        return;
    }
    if (*p == '@') {
        if (!strncmp(p + 1, "frame", 5) && !isalnum((unsigned char)p[6]) && p[6] != '_') {
            p += 6;
            tok.k = T_RETAG;
            return;
        }
        p++;
        tok.k = T_MATMUL;
        return;
    }
    if (strchr("+-*/^()[],;=", *p)) { tok.k = *p++; return; }
    die(cur_line, "unexpected character '%c'", *p);
}

/* ---------- AST helpers ---------- */
static Node *mk(int kind)
{
    Node *n = xrealloc(NULL, sizeof *n);
    memset(n, 0, sizeof *n);
    n->kind = kind;
    n->line = tok.line;
    return n;
}

static void add_kid(Node *n, Node *k)
{
    n->kids = xrealloc(n->kids, (size_t)(n->nk + 1) * sizeof *n->kids);
    n->kids[n->nk++] = k;
}

static void expect(int k, const char *what)
{
    if (tok.k != k) die(tok.line, "expected %s", what);
    next();
}

static int int_lit(int lo, int hi, const char *what)
{
    if (tok.k != T_NUM || !integer_token || tok.num < lo || tok.num > hi)
        die(tok.line, "%s must be an integer literal in [%d, %d]", what, lo, hi);
    int v = (int)tok.num;
    next();
    return v;
}

/* ---------- parser ----------
 * program := {stmt NL}
 * stmt    := 'frame' ID | 'let' ID '=' expr | 'print' ID
 * expr    := add ['@frame' ID]
 * add     := mul {('+'|'-') mul}
 * mul     := unary {('*'|'/'|'@') unary}
 * unary   := '-' unary | pow
 * pow     := postfix ['^' ['-'] INT]
 * postfix := primary {'[' INT ']'}
 * primary := NUM | ID | ID '(' args ')' | '(' expr ')' | '[' rows ']'
 */
static Node *parse_expr(void);

static Node *parse_matrix(void)
{
    /* shortcut: entries are numeric literals only; multiply by a unit afterwards. */
    Node *n = mk(N_MAT);
    next();
    int c = 0;
    for (;;) {
        double sign = 1.0;
        if (tok.k == '-') { sign = -1.0; next(); }
        if (tok.k != T_NUM) die(tok.line, "matrix entries must be numeric literals (multiply by a unit afterwards)");
        if (n->nv == MAX_ELEMS) die(tok.line, "matrix literal has more than %d entries", MAX_ELEMS);
        n->vals = xrealloc(n->vals, (size_t)(n->nv + 1) * sizeof *n->vals);
        n->vals[n->nv++] = sign * tok.num;
        c++;
        next();
        if (tok.k == ',') { next(); continue; }
        if (tok.k != ';' && tok.k != ']') die(tok.line, "expected ',', ';' or ']' in matrix literal");
        if (n->rows == 0) n->cols = c;
        else if (c != n->cols) die(n->line, "ragged matrix literal: row %d has %d entries, expected %d", n->rows + 1, c, n->cols);
        n->rows++;
        c = 0;
        int end = tok.k == ']';
        next();
        if (end) break;
    }
    return n;
}

static Node *parse_primary(void)
{
    Node *n;
    if (tok.k == T_NUM) { n = mk(N_NUM); n->num = tok.num; n->ival = integer_token; next(); return n; }
    if (tok.k == T_ID) {
        n = mk(N_VAR);
        strcpy(n->name, tok.id);
        next();
        if (tok.k == '(') {
            n->kind = N_CALL;
            next();
            if (tok.k != ')')
                for (;;) {
                    add_kid(n, parse_expr());
                    if (tok.k != ',') break;
                    next();
                }
            expect(')', "')'");
        }
        return n;
    }
    if (tok.k == '(') { next(); n = parse_expr(); expect(')', "')'"); return n; }
    if (tok.k == '[') return parse_matrix();
    die(tok.line, "expected an expression");
    return NULL;
}

static Node *parse_postfix(void)
{
    Node *e = parse_primary();
    while (tok.k == '[') {
        Node *n = mk(N_INDEX);
        next();
        n->ival = int_lit(0, MAX_ELEMS, "row index");
        expect(']', "']'");
        add_kid(n, e);
        e = n;
    }
    return e;
}

static Node *parse_pow(void)
{
    Node *e = parse_postfix();
    if (tok.k != '^') return e;
    Node *n = mk(N_POW);
    next();
    int sign = 1;
    if (tok.k == '-') { sign = -1; next(); }
    n->ival = sign * int_lit(0, INT_MAX, "integer exponent");
    add_kid(n, e);
    return n;
}

static Node *parse_unary(void)
{
    if (tok.k != '-') return parse_pow();
    Node *n = mk(N_NEG);
    next();
    add_kid(n, parse_unary());
    return n;
}

static Node *bin(int op, Node *a, Node *b)
{
    Node *n = mk(N_BIN);
    n->op = op;
    n->line = a->line;
    add_kid(n, a);
    add_kid(n, b);
    return n;
}

static Node *parse_mul(void)
{
    Node *e = parse_unary();
    while (tok.k == '*' || tok.k == '/' || tok.k == T_MATMUL) {
        int op = tok.k == T_MATMUL ? '@' : tok.k;
        next();
        e = bin(op, e, parse_unary());
    }
    return e;
}

static Node *parse_add(void)
{
    Node *e = parse_mul();
    while (tok.k == '+' || tok.k == '-') {
        int op = tok.k;
        next();
        e = bin(op, e, parse_mul());
    }
    return e;
}

static Node *parse_expr(void)
{
    Node *e = parse_add();
    if (tok.k != T_RETAG) return e;
    Node *n = mk(N_RETAG);
    next();
    if (tok.k != T_ID) die(tok.line, "expected a frame name after '@frame'");
    strcpy(n->name, tok.id);
    next();
    add_kid(n, e);
    return n;
}

static void expect_name(const char *what)
{
    if (tok.k != T_ID) die(tok.line, "expected %s", what);
}

Stmt *parse_program(const char *text, int *count)
{
    Stmt *st = NULL;
    int ns = 0;
    p = text;
    next();
    for (;;) {
        while (tok.k == T_NL) next();
        if (tok.k == T_EOF) break;
        expect_name("'frame', 'let' or 'print'");
        Stmt s;
        memset(&s, 0, sizeof s);
        s.line = tok.line;
        if (!strcmp(tok.id, "frame")) {
            s.kind = S_FRAME;
            next();
            expect_name("a frame name");
            if (find_frame(tok.id) != F_UNKNOWN) die(tok.line, "frame '%s' already declared", tok.id);
            if (nframes == MAX_FRAMES) die(tok.line, "too many frames (max %d)", MAX_FRAMES);
            strcpy(frames[nframes++], tok.id);
            strcpy(s.name, tok.id);
            next();
        } else if (!strcmp(tok.id, "let")) {
            s.kind = S_LET;
            next();
            expect_name("a variable name");
            if (find_sym(tok.id)) die(tok.line, "'%s' is already defined", tok.id);
            if (find_unit(tok.id)) die(tok.line, "'%s' is a unit name", tok.id);
            strcpy(s.name, tok.id);
            next();
            expect('=', "'='");
            s.e = parse_expr();
            check(s.e);
            if (nsyms == MAX_SYMS) die(s.line, "too many variables (max %d)", MAX_SYMS);
            strcpy(syms[nsyms].name, s.name);
            syms[nsyms++].e = s.e;
        } else if (!strcmp(tok.id, "print")) {
            s.kind = S_PRINT;
            next();
            expect_name("a variable name");
            if (!find_sym(tok.id)) die(tok.line, "unknown variable '%s'", tok.id);
            strcpy(s.name, tok.id);
            next();
        } else {
            die(tok.line, "unknown statement '%s' (expected frame, let or print)", tok.id);
        }
        if (tok.k != T_NL && tok.k != T_EOF) die(tok.line, "expected end of line");
        st = xrealloc(st, (size_t)(ns + 1) * sizeof *st);
        st[ns++] = s;
    }
    *count = ns;
    return st;
}
