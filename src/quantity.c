#include "precision.h"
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

Dimension dimension_from_integers(const int64_t exponents[DIMCOUNT])
{
    Dimension d = rdim_zero();
    for (int i = 0; i < DIMCOUNT; i++)
        d.exponent[i].numerator = exponents[i];
    return d;
}

bool dimension_equal(Dimension a, Dimension b)
{
    return rdim_equal(a, b);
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

    Dimension dimension;
    if (!rdim_add(a.dimension, b.dimension, &dimension))
        return QUANTITY_EXPONENT_OVERFLOW;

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

    Dimension dimension;
    if (!rdim_subtract(a.dimension, b.dimension, &dimension))
        return QUANTITY_EXPONENT_OVERFLOW;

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

QuantityCheck power(
    Quantity base,
    int64_t exponent,
    Quantity *result
)
{
    if (result == NULL) {
        return QUANTITY_INVALID_ARGUMENT;
    }

    if (!isfinite(base.magnitude)) {
        return QUANTITY_NUMERICAL_ERROR;
    }

    Dimension dimensionless = rdim_zero();

    Quantity accumulator =
    quantity_create(1.0, dimensionless);

    if (exponent == 0) {

        if (base.magnitude == 0.0) {
            return QUANTITY_INVALID_ARGUMENT;
        }

        *result = accumulator;
        return QUANTITY_OK;
    }

    uint64_t remaining;

    if (exponent < 0) {

        QuantityCheck status =
        divide(accumulator, base, &base);

        if (status != QUANTITY_OK) {
            return status;
        }

        remaining = (uint64_t)(-(exponent + 1)) + 1;

    } else {
        remaining = (uint64_t)exponent;
    }

    while (remaining > 0) {

        if (remaining & 1) {

            QuantityCheck status =
            multiply(accumulator, base, &accumulator);

            if (status != QUANTITY_OK) {
                return status;
            }
        }

        remaining >>= 1;

        if (remaining > 0) {

            QuantityCheck status =
            multiply(base, base, &base);

            if (status != QUANTITY_OK) {
                return status;
            }
        }
    }

    *result = accumulator;

    return QUANTITY_OK;
}
