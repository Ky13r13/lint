#ifndef RATIONAL_DIMENSION_H
#define RATIONAL_DIMENSION_H

#include "rational.h"
typedef enum {
    MASS,
    LENGTH,
    TIME,
    CURRENT,
    TEMPERATURE,
    NPARTICLES,
    LUMINTENT,
    DIMCOUNT
} BaseDimension;

typedef struct {
    Rational exponent[DIMCOUNT];
} RationalDimension;

RationalDimension rdim_zero(void);

bool rdim_equal(
    RationalDimension a,
    RationalDimension b
);

bool rdim_add(
    RationalDimension a,
    RationalDimension b,
    RationalDimension *result
);

bool rdim_subtract(
    RationalDimension a,
    RationalDimension b,
    RationalDimension *result
);

bool rdim_scale(
    RationalDimension a,
    Rational scalar,
    RationalDimension *result
);

#endif
