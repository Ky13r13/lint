#include "quantity.h"
#include <math.h>
#include <stddef.h>


Quantity quantity_create(double magnitude, Dimension dimension)
{
    Quantity q;

    q.magnitude = magnitude;
    q.dimension = dimension;

    return q;
}

bool dimension_equal(Dimension a, Dimension b)
{
    for(int i =0; i<DIMCOUNT; i++){
        if (a.exponent[i] != b.exponent[i]){
            return false;
        }
    }
    return true;
}

QuantityCheck add(
    Quantity a,
    Quantity b,
    Quantity *result
)
{
    if (result == NULL) {
        return QUANTITY_INVALID_ARGUMENT;
    }

    if (!dimension_equal(a.dimension, b.dimension)) {
        return QUANTITY_DIMENSION_ERROR;
    }

    if (!isfinite(a.magnitude) || !isfinite(b.magnitude)) {
        return QUANTITY_NUMERICAL_ERROR;
    }

    double magnitude = a.magnitude + b.magnitude;

    if (!isfinite(magnitude)) {
        return QUANTITY_NUMERICAL_ERROR;
    }

    *result = quantity_create(magnitude, a.dimension);

    return QUANTITY_OK;
}