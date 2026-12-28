#include <stdio.h>
#include <assert.h>
#include <float.h>
#include "quantity.h"

int main(void)
{
    Dimension length = dimension_from_integers((int64_t[DIMCOUNT]){[LENGTH] = 1});

    Dimension area = dimension_from_integers((int64_t[DIMCOUNT]){[LENGTH] = 2});

    Dimension volume = dimension_from_integers((int64_t[DIMCOUNT]){[LENGTH] = 3});

    Dimension inverse_length = dimension_from_integers((int64_t[DIMCOUNT]){[LENGTH] = -1});

    Dimension dimensionless = rdim_zero();

    Quantity x = quantity_create(2.0, length);
    Quantity zero = quantity_create(0.0, length);
    Quantity result = {0};

    // Positive exponent
    assert(power(x, 2, &result) == QUANTITY_OK);
    assert(result.magnitude == 4.0);
    assert(dimension_equal(result.dimension, area));

    // Cubic exponent
    assert(power(x, 3, &result) == QUANTITY_OK);
    assert(result.magnitude == 8.0);
    assert(dimension_equal(result.dimension, volume));

    // Negative exponent
    assert(power(x, -1, &result) == QUANTITY_OK);
    assert(result.magnitude == 0.5);
    assert(dimension_equal(
        result.dimension, inverse_length));

    // Zero exponent
    assert(power(x, 0, &result) == QUANTITY_OK);
    assert(result.magnitude == 1.0);
    assert(dimension_equal(
        result.dimension, dimensionless));

    // Undefined operations
    assert(power(zero, 0, &result)
    == QUANTITY_INVALID_ARGUMENT);

    assert(power(zero, -1, &result)
    == QUANTITY_DIVISION_BY_ZERO);

    // Numerical overflow
    Quantity large = quantity_create(DBL_MAX, length);

    assert(power(large, 2, &result)
    == QUANTITY_NUMERICAL_ERROR);

    // Dimensional overflow
    Dimension extreme_dim = dimension_from_integers((int64_t[DIMCOUNT]){[LENGTH] = INT64_MAX});

    Quantity extreme =
    quantity_create(1.0, extreme_dim);

    assert(power(extreme, 2, &result)
    == QUANTITY_EXPONENT_OVERFLOW);

    // Verify destination remains unchanged
    assert(result.magnitude == 1.0);
    assert(dimension_equal(
        result.dimension, dimensionless));

    // Minimum representable exponent
    Quantity unit = quantity_create(1.0, length);

    assert(power(unit, INT64_MIN, &result)
    == QUANTITY_OK);

    assert(result.dimension.exponent[LENGTH].numerator
    == INT64_MIN);

    // Maximum representable exponent
    assert(power(unit, INT64_MAX, &result)
    == QUANTITY_OK);

    assert(result.dimension.exponent[LENGTH].numerator
    == INT64_MAX);

    printf("All exponentiation tests passed.\n");

    return 0;
}
