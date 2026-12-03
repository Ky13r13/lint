#include <stdio.h>
#include <assert.h>
#include "rational_dimension.h"

int main(void)
{
    RationalDimension zero = rdim_zero();
    RationalDimension length = rdim_zero();

    assert(rational_create(
        1, 1, &length.exponent[LENGTH]));

    Rational half, third, two;

    assert(rational_create(1, 2, &half));
    assert(rational_create(1, 3, &third));
    assert(rational_create(2, 1, &two));

    RationalDimension a, b, result;

    // Fractional scaling
    assert(rdim_scale(length, half, &a));

    assert(a.exponent[LENGTH].numerator == 1);
    assert(a.exponent[LENGTH].denominator == 2);

    assert(rdim_scale(length, third, &b));

    // Fractional dimensional addition
    assert(rdim_add(a, b, &result));

    assert(result.exponent[LENGTH].numerator == 5);
    assert(result.exponent[LENGTH].denominator == 6);

    // Fractional dimensional subtraction
    assert(rdim_subtract(a, b, &result));

    assert(result.exponent[LENGTH].numerator == 1);
    assert(result.exponent[LENGTH].denominator == 6);

    // Identity
    assert(rdim_add(a, zero, &result));
    assert(rdim_equal(a, result));

    // Cancellation
    assert(rdim_subtract(a, a, &result));
    assert(rdim_equal(result, zero));

    // Recover original dimension
    assert(rdim_scale(a, two, &result));
    assert(rdim_equal(result, length));

    // Representational overflow
    RationalDimension extreme = rdim_zero();

    assert(rational_create(
        INT64_MAX, 1, &extreme.exponent[LENGTH]));

    assert(!rdim_scale(extreme, two, &result));

    // Destination preserved
    assert(rdim_equal(result, length));

    // Memory comparison
    printf("Integer dimension size: %zu bytes\n",
           sizeof(Dimension));

    printf("Rational dimension size: %zu bytes\n",
           sizeof(RationalDimension));

    printf("All rational dimension tests passed.\n");

    return 0;
}
