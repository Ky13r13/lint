#include <stdio.h>
#include <assert.h>
#include "shared_dimension.h"
#include "rational_dimension.h"

int main(void)
{
    SharedRationalDimension zero = sdim_zero();

    SharedRationalDimension a, b, result;

    int64_t length[DIMCOUNT] = {
        [LENGTH] = 1
    };

    int64_t mass[DIMCOUNT] = {
        [MASS] = 1
    };

    // Construction
    assert(sdim_create(length, 2, &a));
    assert(sdim_create(length, 3, &b));

    // Addition: 1/2 + 1/3 = 5/6
    assert(sdim_add(a, b, &result));

    assert(result.numerator[LENGTH] == 5);
    assert(result.denominator == 6);

    // Subtraction: 1/2 - 1/3 = 1/6
    assert(sdim_subtract(a, b, &result));

    assert(result.numerator[LENGTH] == 1);
    assert(result.denominator == 6);

    // Identity
    assert(sdim_add(a, zero, &result));
    assert(sdim_equal(a, result));

    // Cancellation
    assert(sdim_subtract(a, a, &result));
    assert(sdim_equal(result, zero));

    // Scaling
    Rational two;

    assert(rational_create(2, 1, &two));
    assert(sdim_scale(a, two, &result));

    assert(result.numerator[LENGTH] == 1);
    assert(result.denominator == 1);

    // Multiple independent dimensions
    assert(sdim_create(mass, 3, &b));
    assert(sdim_add(a, b, &result));

    assert(result.numerator[MASS] == 2);
    assert(result.numerator[LENGTH] == 3);
    assert(result.denominator == 6);

    // Global canonical reduction
    int64_t unreduced[DIMCOUNT] = {
        [MASS] = 12,
        [LENGTH] = 8,
        [TIME] = -24
    };

    assert(sdim_create(unreduced, 24, &result));

    assert(result.numerator[MASS] == 3);
    assert(result.numerator[LENGTH] == 2);
    assert(result.numerator[TIME] == -6);
    assert(result.denominator == 6);

    // Preserve destination following failure
    SharedRationalDimension previous = result;

    // Unrepresentable common denominator
    assert(sdim_create(length, INT64_MAX, &a));
    assert(sdim_create(mass, INT64_MAX - 1, &b));

    assert(!sdim_add(a, b, &result));
    assert(sdim_equal(result, previous));

    // Large intermediates, representable result
    int64_t large[DIMCOUNT] = {
        [LENGTH] = INT64_MAX - 1
    };

    assert(sdim_create(length, INT64_MAX, &a));
    assert(sdim_create(large, INT64_MAX, &b));

    assert(sdim_add(a, b, &result));

    assert(result.numerator[LENGTH] == 1);
    assert(result.denominator == 1);

    printf("Integer dimension: %zu bytes\n",
           sizeof(Dimension));

    printf("Independent rational: %zu bytes\n",
           sizeof(RationalDimension));

    printf("Shared rational: %zu bytes\n",
           sizeof(SharedRationalDimension));

    printf("All shared dimension tests passed.\n");

    return 0;
}
