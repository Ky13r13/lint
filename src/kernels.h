#include "precision.h"
#ifndef LINT_KERNELS_H
#define LINT_KERNELS_H

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>

/* Magnitude operations for C emitted by lintc. No per-element dimension tags. */
static inline void numeric_error(const char *reason)
{
    fprintf(stderr, "numerical error: %s\n", reason);
    exit(EXIT_FAILURE);
}

static inline int unit_quaternion(const double *q)
{
    double norm = hypot(hypot(q[0], q[1]), hypot(q[2], q[3]));
    return isfinite(norm) && fabs(norm - 1.0) <= 32 * DBL_EPSILON;
}

/* Row-vector matrix for the vector part of q (0,v) conjugate(q). */
static inline void quaternion_matrix(const double *q, double *r)
{
    if (!unit_quaternion(q)) numeric_error("rotation_quat requires a unit quaternion");
    double w = q[0], x = q[1], y = q[2], z = q[3];
    r[0] = (w*w + x*x) - (y*y + z*z);
    r[1] = 2*(x*y + w*z);
    r[2] = 2*(x*z - w*y);
    r[3] = 2*(x*y - w*z);
    r[4] = (w*w + y*y) - (x*x + z*z);
    r[5] = 2*(y*z + w*x);
    r[6] = 2*(x*z + w*y);
    r[7] = 2*(y*z - w*x);
    r[8] = (w*w + z*z) - (x*x + y*y);
}

static inline double finite_result(double x)
{
    if (!isfinite(x)) numeric_error("nonfinite magnitude");
    return x;
}

static inline double checked_product(double a, double b)
{
    double p = finite_result(a * b);
    if (p == 0 && a != 0 && b != 0) numeric_error("product underflowed to zero");
    return p;
}

static inline double checked_quotient(double a, double b)
{
    if (b == 0) numeric_error("division by zero");
    double q = finite_result(a / b);
    if (q == 0 && a != 0) numeric_error("quotient underflowed to zero");
    return q;
}

/* Match the scalar engine's order of operations for integer powers. */
static inline double integer_power(double x, int exponent)
{
    if (x == 0 && exponent == 0) numeric_error("zero to the zeroth power");
    unsigned int n = (unsigned int)exponent;
    if (exponent < 0) {
        x = checked_quotient(1, x);
        n = 0u - n;
    }
    double acc = 1;
    while (n) {
        if (n & 1u) acc = checked_product(acc, x);
        n >>= 1;
        if (n) x = checked_product(x, x);
    }
    return acc;
}

/* Neumaier accumulation of one rounded product. */
static inline void add_compensated(double product, double *sum, double *correction)
{
    double next = finite_result(*sum + product);
    double lost = fabs(*sum) >= fabs(product)
        ? (*sum - next) + product : (product - next) + *sum;
    *correction = finite_result(*correction + lost);
    *sum = next;
}

static inline double inner_product(const double *x, const double *y, int n, int stride)
{
    double sum = 0, correction = 0;
    for (int k = 0; k < n; k++)
        add_compensated(checked_product(x[k], y[k * stride]), &sum, &correction);
    return finite_result(sum + correction);
}

/* Copy one strided column once and reuse it for each output row. */
static inline void packed_matrix_product(const double *a, const double *b, double *out,
                                         int rows, int inner, int cols, double *column)
{
    for (int j = 0; j < cols; j++) {
        for (int k = 0; k < inner; k++) column[k] = b[k * cols + j];
        for (int i = 0; i < rows; i++)
            out[i * cols + j] = inner_product(a + i * inner, column, inner, 1);
    }
}

/* Row convention: form T R, then multiply by R-transpose on the left. */
static inline void rotate_tensor(const double *tensor, const double *rotation, double *out)
{
    double intermediate[9], column[3], row[3];
    packed_matrix_product(tensor, rotation, intermediate, 3, 3, 3, column);
    for (int i = 0; i < 3; i++) {
        for (int k = 0; k < 3; k++) row[k] = rotation[3*k+i];
        for (int j = 0; j < 3; j++)
            out[3*i+j] = inner_product(row, intermediate+j, 3, 3);
    }
}

static inline void cross3(const double *x, const double *y, double *z)
{
    for (int i = 0; i < 3; i++) {
        int j = (i + 1) % 3, k = (i + 2) % 3;
        z[i] = finite_result(checked_product(x[j], y[k]) - checked_product(x[k], y[j]));
    }
}

static inline double angle3(const double *x, const double *y)
{
    double sx = fmax(fabs(x[0]), fmax(fabs(x[1]), fabs(x[2])));
    double sy = fmax(fabs(y[0]), fmax(fabs(y[1]), fabs(y[2])));
    if (sx == 0 || sy == 0) numeric_error("angle of zero vector");
    double a[3], b[3];
    for (int i = 0; i < 3; i++) {
        a[i] = checked_quotient(x[i], sx);
        b[i] = checked_quotient(y[i], sy);
    }
    double cross[3];
    cross3(a, b, cross);
    return atan2(hypot(hypot(cross[0], cross[1]), cross[2]), inner_product(a, b, 3, 1));
}

#endif
