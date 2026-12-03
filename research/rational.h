#ifndef RATIONAL_H
#define RATIONAL_H

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    int64_t numerator;
    int64_t denominator;
} Rational;

bool rational_create(
    int64_t numerator,
    int64_t denominator,
    Rational *result
);
bool rational_add(
    Rational a,
    Rational b,
    Rational *result
);

bool rational_subtract(
    Rational a,
    Rational b,
    Rational *result
);
bool rational_multiply(
    Rational a,
    Rational b,
    Rational *result
);

bool rational_divide(
    Rational a,
    Rational b,
    Rational *result
);
#endif
