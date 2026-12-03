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

QuantityCheck subtract(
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

    double magnitude = a.magnitude - b.magnitude;

    if (!isfinite(magnitude)) {
        return QUANTITY_NUMERICAL_ERROR;
    }

    *result = quantity_create(magnitude, a.dimension);

    return QUANTITY_OK;
}

static bool exponent_add(
    int64_t a,
    int64_t b,
    int64_t *result
)
{
    if (b > 0 && a > INT64_MAX - b) {
        return false;
    }

    if (b < 0 && a < INT64_MIN - b) {
        return false;
    }

    *result = a + b;

    return true;
}

static bool exponent_subtract(
    int64_t a,
    int64_t b,
    int64_t *result
)
{
    if (b > 0 && a < INT64_MIN + b) {
        return false;
    }

    if (b < 0 && a > INT64_MAX + b) {
        return false;
    }

    *result = a - b;

    return true;
}
QuantityCheck multiply(
    Quantity a,
    Quantity b,
    Quantity *result
)
{
    if (result == NULL) {
        return QUANTITY_INVALID_ARGUMENT;
    }

    if (!isfinite(a.magnitude) || !isfinite(b.magnitude)) {
        return QUANTITY_NUMERICAL_ERROR;
    }

    Dimension dimension = {0};

    for (int i = 0; i < DIMCOUNT; i++) {

        if (!exponent_add(
            a.dimension.exponent[i],
            b.dimension.exponent[i],
            &dimension.exponent[i])) {

            return QUANTITY_EXPONENT_OVERFLOW;
            }
    }

    double magnitude = a.magnitude * b.magnitude;

    if (!isfinite(magnitude)) {
        return QUANTITY_NUMERICAL_ERROR;
    }

    if (magnitude == 0.0 &&
        a.magnitude != 0.0 &&
        b.magnitude != 0.0) {

        return QUANTITY_NUMERICAL_ERROR;
        }

        *result = quantity_create(magnitude, dimension);

    return QUANTITY_OK;
}

QuantityCheck divide(
    Quantity a,
    Quantity b,
    Quantity *result
)
{
    if (result == NULL) {
        return QUANTITY_INVALID_ARGUMENT;
    }

    if (!isfinite(a.magnitude) || !isfinite(b.magnitude)) {
        return QUANTITY_NUMERICAL_ERROR;
    }

    if (b.magnitude == 0.0) {
        return QUANTITY_DIVISION_BY_ZERO;
    }

    Dimension dimension = {0};

    for (int i = 0; i < DIMCOUNT; i++) {

        if (!exponent_subtract(
            a.dimension.exponent[i],
            b.dimension.exponent[i],
            &dimension.exponent[i])) {

            return QUANTITY_EXPONENT_OVERFLOW;
            }
    }

    double magnitude = a.magnitude / b.magnitude;

    if (!isfinite(magnitude)) {
        return QUANTITY_NUMERICAL_ERROR;
    }

    if (magnitude == 0.0 && a.magnitude != 0.0) {
        return QUANTITY_NUMERICAL_ERROR;
    }

    *result = quantity_create(magnitude, dimension);

    return QUANTITY_OK;
}
