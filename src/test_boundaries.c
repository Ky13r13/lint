#include <stdio.h>
#include <assert.h>
#include <stdint.h>
#include "quantity.h"

int main(void)
{
    Dimension max_dim = dimension_from_integers((int64_t[DIMCOUNT]){[MASS] = INT64_MAX});

    Dimension min_dim = dimension_from_integers((int64_t[DIMCOUNT]){[MASS] = INT64_MIN});

    Dimension positive_dim = dimension_from_integers((int64_t[DIMCOUNT]){[MASS] = 1});

    Dimension negative_dim = dimension_from_integers((int64_t[DIMCOUNT]){[MASS] = -1});

    Dimension zero_dim = rdim_zero();

    Quantity max = quantity_create(1.0, max_dim);
    Quantity min = quantity_create(1.0, min_dim);
    Quantity pos = quantity_create(1.0, positive_dim);
    Quantity neg = quantity_create(1.0, negative_dim);
    Quantity zero = quantity_create(1.0, zero_dim);

    Quantity result = {0};

    // Valid upper boundary
    assert(multiply(max, zero, &result) == QUANTITY_OK);
    assert(dimension_equal(result.dimension, max_dim));

    // Valid lower boundary
    assert(multiply(min, zero, &result) == QUANTITY_OK);
    assert(dimension_equal(result.dimension, min_dim));

    // Multiplication exponent overflow
    assert(multiply(max, pos, &result)
    == QUANTITY_EXPONENT_OVERFLOW);

    assert(multiply(min, neg, &result)
    == QUANTITY_EXPONENT_OVERFLOW);

    // Division exponent overflow
    assert(divide(min, pos, &result)
    == QUANTITY_EXPONENT_OVERFLOW);

    assert(divide(max, neg, &result)
    == QUANTITY_EXPONENT_OVERFLOW);

    // Verify destination remains unchanged
    assert(result.magnitude == 1.0);
    assert(dimension_equal(result.dimension, min_dim));

    // Cancellation at the lower boundary
    assert(divide(min, min, &result) == QUANTITY_OK);
    assert(dimension_equal(result.dimension, zero_dim));

    // Inverse cannot be represented
    assert(divide(zero, min, &result)
    == QUANTITY_EXPONENT_OVERFLOW);

    // Extreme operands with representable result
    assert(multiply(max, min, &result) == QUANTITY_OK);
    assert(dimension_equal(result.dimension, negative_dim));

    printf("All dimensional boundary tests passed.\n");

    return 0;
}
