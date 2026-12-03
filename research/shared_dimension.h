#ifndef SHARED_DIMENSION_H
#define SHARED_DIMENSION_H

#include "rational.h"
#include "../src/quantity.h"

typedef struct {
    int64_t numerator[DIMCOUNT];
    int64_t denominator;
} SharedRationalDimension;

SharedRationalDimension sdim_zero(void);

bool sdim_create(
    const int64_t numerator[DIMCOUNT],
    int64_t denominator,
    SharedRationalDimension *result
);

bool sdim_equal(
    SharedRationalDimension a,
    SharedRationalDimension b
);

bool sdim_add(
    SharedRationalDimension a,
    SharedRationalDimension b,
    SharedRationalDimension *result
);

bool sdim_subtract(
    SharedRationalDimension a,
    SharedRationalDimension b,
    SharedRationalDimension *result
);

bool sdim_scale(
    SharedRationalDimension a,
    Rational scalar,
    SharedRationalDimension *result
);

#endif
