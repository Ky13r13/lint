#include <stdio.h>
#include "quantity.h"
#include <assert.h>
#include <float.h>
int main(void)
{
    Dimension force_dim = dimension_from_integers((int64_t[DIMCOUNT]){
            [MASS] = 1,
            [LENGTH] = 1,
            [TIME] = -2
        });

    Dimension mass_dim = dimension_from_integers((int64_t[DIMCOUNT]){
            [MASS] = 1
        });

    Dimension dimensionless = rdim_zero();

    Quantity a = quantity_create(98.1, force_dim);
    Quantity b = quantity_create(50.0, force_dim);
    Quantity c = quantity_create(10.0, mass_dim);

    assert(dimension_equal(a.dimension, b.dimension));
    assert(!dimension_equal(a.dimension, c.dimension));
    assert(dimension_equal(dimensionless, dimensionless));
    assert(!dimension_equal(force_dim, dimensionless));
    Quantity x = quantity_create(10.0, force_dim);
    Quantity y = quantity_create(20.0, force_dim);
    Quantity z = quantity_create(5.0, mass_dim);

    Quantity result = {0};

    // Valid addition
    assert(add(x, y, &result) == QUANTITY_OK);
    assert(result.magnitude == 30.0);
    assert(dimension_equal(result.dimension, force_dim));

    // Invalid dimensional addition
    assert(add(x, z, &result)
        == QUANTITY_DIMENSION_ERROR);

    // Verify that a failed operation preserves the result
    assert(result.magnitude == 30.0);
    assert(dimension_equal(result.dimension, force_dim));

    // Verify original operands remain unchanged
    assert(x.magnitude == 10.0);
    assert(y.magnitude == 20.0);

    // Numerical overflow
    Quantity large = quantity_create(DBL_MAX, force_dim);

    assert(add(large, large, &result)
        == QUANTITY_NUMERICAL_ERROR);

    // Invalid destination
    assert(add(x, y, NULL)
        == QUANTITY_INVALID_ARGUMENT);
    printf("All dimensional equality tests passed.\n");

    return 0;
}