#include <stdio.h>
#include <assert.h>
#include <float.h>
#include <math.h>
#include "quantity.h"

int main(void)
{
    Dimension dim = {0};

    Quantity max = quantity_create(DBL_MAX, dim);
    Quantity min = quantity_create(DBL_MIN, dim);
    Quantity tiny = quantity_create(DBL_TRUE_MIN, dim);

    Quantity zero = quantity_create(0.0, dim);
    Quantity one = quantity_create(1.0, dim);
    Quantity two = quantity_create(2.0, dim);
    Quantity half = quantity_create(0.5, dim);

    Quantity nan_q = quantity_create(NAN, dim);
    Quantity inf_q = quantity_create(INFINITY, dim);

    Quantity result = quantity_create(42.0, dim);

    // Overflow
    assert(add(max, max, &result)
    == QUANTITY_NUMERICAL_ERROR);

    assert(multiply(max, two, &result)
    == QUANTITY_NUMERICAL_ERROR);

    assert(divide(max, half, &result)
    == QUANTITY_NUMERICAL_ERROR);

    // Division by zero
    assert(divide(one, zero, &result)
    == QUANTITY_DIVISION_BY_ZERO);

    // Nonfinite operands
    assert(add(nan_q, one, &result)
    == QUANTITY_NUMERICAL_ERROR);

    assert(subtract(inf_q, one, &result)
    == QUANTITY_NUMERICAL_ERROR);

    assert(multiply(inf_q, zero, &result)
    == QUANTITY_NUMERICAL_ERROR);

    assert(divide(one, inf_q, &result)
    == QUANTITY_NUMERICAL_ERROR);

    // Underflow to zero
    assert(multiply(tiny, half, &result)
    == QUANTITY_NUMERICAL_ERROR);

    assert(divide(tiny, two, &result)
    == QUANTITY_NUMERICAL_ERROR);

    // Failed operations preserve destination
    assert(result.magnitude == 42.0);
    assert(dimension_equal(result.dimension, dim));

    // Representable subnormal result
    assert(multiply(min, half, &result)
    == QUANTITY_OK);

    assert(fpclassify(result.magnitude) == FP_SUBNORMAL);

    // Valid maximum magnitude
    assert(multiply(max, one, &result)
    == QUANTITY_OK);

    assert(result.magnitude == DBL_MAX);


    Quantity a = quantity_create(1e16, dim);
    Quantity b = quantity_create(1.0, dim);
    Quantity intermediate;

    assert(add(a, b, &intermediate) == QUANTITY_OK);
    assert(subtract(intermediate, a, &result) == QUANTITY_OK);

    printf("Expected result: 1\n");
    printf("Computed result: %.17g\n", result.magnitude);
    printf("All numerical boundary tests passed.\n");

    return 0;
}
