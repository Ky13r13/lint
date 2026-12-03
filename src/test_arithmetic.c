#include <stdio.h>
#include <assert.h>
#include <float.h>
#include <math.h>
#include "quantity.h"

int main(void)
{
    Dimension mass_dim = {
        .exponent = {[MASS] = 1}
    };

    Dimension acceleration_dim = {
        .exponent = {
            [LENGTH] = 1,
            [TIME] = -2
        }
    };

    Dimension force_dim = {
        .exponent = {
            [MASS] = 1,
            [LENGTH] = 1,
            [TIME] = -2
        }
    };

    Dimension dimensionless = {0};

    Quantity mass = quantity_create(10.0, mass_dim);
    Quantity acceleration =
    quantity_create(5.0, acceleration_dim);

    Quantity force = quantity_create(50.0, force_dim);

    Quantity result = {0};

    // SUBTRACTION

    assert(subtract(force, force, &result)
    == QUANTITY_OK);

    assert(result.magnitude == 0.0);
    assert(dimension_equal(result.dimension, force_dim));

    assert(subtract(force, mass, &result)
    == QUANTITY_DIMENSION_ERROR);

    // MULTIPLICATION

    assert(multiply(mass, acceleration, &result)
    == QUANTITY_OK);

    assert(result.magnitude == 50.0);
    assert(dimension_equal(result.dimension, force_dim));

    // DIVISION

    assert(divide(force, mass, &result)
    == QUANTITY_OK);

    assert(result.magnitude == 5.0);

    assert(dimension_equal(
        result.dimension, acceleration_dim));

    // DIMENSIONAL CANCELLATION

    assert(divide(force, force, &result)
    == QUANTITY_OK);

    assert(result.magnitude == 1.0);

    assert(dimension_equal(
        result.dimension, dimensionless));

    // DIVISION BY ZERO

    Quantity zero = quantity_create(0.0, mass_dim);

    assert(divide(force, zero, &result)
    == QUANTITY_DIVISION_BY_ZERO);

    // DIMENSIONAL OVERFLOW

    Dimension extreme_dim = {
        .exponent = {[MASS] = INT64_MAX}
    };

    Quantity extreme = quantity_create(1.0, extreme_dim);

    assert(multiply(extreme, mass, &result)
    == QUANTITY_EXPONENT_OVERFLOW);

    Dimension minimum_dim = {
        .exponent = {[MASS] = INT64_MIN}
    };

    Quantity minimum = quantity_create(1.0, minimum_dim);

    assert(divide(minimum, mass, &result)
    == QUANTITY_EXPONENT_OVERFLOW);

    // MAGNITUDE OVERFLOW

    Quantity large = quantity_create(DBL_MAX, mass_dim);

    assert(multiply(large, large, &result)
    == QUANTITY_NUMERICAL_ERROR);

    // DESTINATION PRESERVED AFTER FAILURES

    assert(result.magnitude == 1.0);

    assert(dimension_equal(
        result.dimension, dimensionless));

    printf("All arithmetic tests passed.\n");

    return 0;
}
