/* lintc shared declarations.
 * Files: parse.c (diagnostics, lexer, parser, statements), check.c (types),
 *        lintc.c (C codegen and main).
 */
#ifndef LINTC_H
#define LINTC_H
#include <stddef.h>
#include "../research/rational_dimension.h"

enum { F_NONE = -1, F_UNKNOWN = -2 };  /* none, '?', or index into frames[] */
/* shortcut: one value holds at most 1e6 doubles (8 MB static array). */
enum { MAX_ELEMS = 1000000 };
enum { MAX_FRAMES = 64, MAX_SYMS = 1024, NAME_LEN = 64 };

/* Q[RxC](d, f) */
typedef struct { int r, c; RationalDimension d; int frame; bool is_transform, is_rotation, is_tensor; int source, destination; } Type;

/* R2 unit constants; scaled units are normalized to SI at the literal site. */
typedef struct { const char *name; int axis; double scale; } Unit;

enum { N_NUM, N_VAR, N_MAT, N_BIN, N_NEG, N_POW, N_CALL, N_INDEX, N_TRANSFORM, N_QUAT, N_TENSOR_ROTATE, N_RETAG };
typedef struct Node {
    int kind, line, op, ival;   /* op: '+','-','*','/','@'; ival: power, row index, or integer-token flag */
    double num;
    char name[NAME_LEN];        /* variable, function or frame name */
    struct Node **kids;
    int nk;
    double *vals;               /* N_MAT entries, row-major */
    int nv, rows, cols;
    Type t;                     /* filled by the checker */
    char cname[24];             /* filled by codegen */
} Node;

enum { S_FRAME, S_LET, S_PRINT };
typedef struct { int kind, line; char name[NAME_LEN]; Node *e; } Stmt;
typedef struct { char name[NAME_LEN]; Node *e; } Sym;

extern const char *src_name;
extern char frames[MAX_FRAMES][NAME_LEN];
extern int nframes;
extern Sym syms[MAX_SYMS];
extern int nsyms;

void die(int line, const char *fmt, ...);
void *xrealloc(void *p, size_t n);
const Unit *find_unit(const char *name);
int find_frame(const char *name);
const char *frame_str(int f);
char *dim_str(RationalDimension d, char *buf, size_t n);
char *type_str(const Type *t, char *buf, size_t n);
Sym *find_sym(const char *name);
void check(Node *n);
/* Parses and type-checks the whole program; exits via die() on the first error. */
Stmt *parse_program(const char *text, int *count);

#endif
