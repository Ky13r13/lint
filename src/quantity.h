
// mit open courseware pg 29 tbl 2.1 


#ifndef QUANTITY_H
#define QUANTITY_H

#include <stdint.h>
#include <stdbool.h>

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
    int64_t exponent[DIMCOUNT];
} Dimension;

typedef struct {
    double magnitude;
    Dimension dimension;
} Quantity;

//error handling

typedef enum {
    QUANTITY_OK = 0,
    QUANTITY_DIMENSION_ERROR,
    QUANTITY_NUMERICAL_ERROR,
    QUANTITY_INVALID_ARGUMENT,
    QUANTITY_DIVISION_BY_ZERO,
    QUANTITY_EXPONENT_OVERFLOW
} QuantityCheck;

// function declarations for the base
// type, def name, var

Quantity quantity_create(double magnitude, Dimension dimension);

bool dimension_equal(Dimension a, Dimension b);

QuantityCheck add(
    Quantity a,
    Quantity b,
    Quantity *result
);

QuantityCheck subtract(
    Quantity a,
    Quantity b,
    Quantity *result
);

QuantityCheck multiply(
    Quantity a,
    Quantity b,
    Quantity *result
);

QuantityCheck divide(
    Quantity a,
    Quantity b,
    Quantity *result
);
QuantityCheck power(
    Quantity base,
    int64_t exponent,
    Quantity *result
);
#endif
