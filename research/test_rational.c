#include <stdio.h>
#include <assert.h>
#include "rational.h"
#include <stdlib.h>
#include <inttypes.h>
static void verify_rational(
    Rational result,
    int64_t numerator,
    int64_t denominator
)
{
    assert(result.denominator > 0);
    assert(denominator != 0);

    // Mathematical equivalence
    assert(result.numerator * denominator ==
    numerator * result.denominator);

    // Verify canonical representation
    int64_t a = llabs(result.numerator);
    int64_t b = result.denominator;

    while (b != 0) {
        int64_t remainder = a % b;
        a = b;
        b = remainder;
    }

    assert(a == 1);
}
static void test_randomized_rational(void)
{
    srand(543);

    for (int i = 0; i < 100000; i++) {

        int64_t p1 = (rand() % 201) - 100;
        int64_t p2 = (rand() % 201) - 100;

        int64_t q1 = (rand() % 100) + 1;
        int64_t q2 = (rand() % 100) + 1;

        Rational a, b, result;

        assert(rational_create(p1, q1, &a));
        assert(rational_create(p2, q2, &b));

        // Construction
        verify_rational(a, p1, q1);
        verify_rational(b, p2, q2);

        // Addition
        assert(rational_add(a, b, &result));

        verify_rational(
            result,
            p1 * q2 + p2 * q1,
            q1 * q2
        );

        // Subtraction
        assert(rational_subtract(a, b, &result));

        verify_rational(
            result,
            p1 * q2 - p2 * q1,
            q1 * q2
        );

        // Multiplication
        assert(rational_multiply(a, b, &result));

        verify_rational(
            result,
            p1 * p2,
            q1 * q2
        );

        // Division
        if (p2 != 0) {

            assert(rational_divide(a, b, &result));

            verify_rational(
                result,
                p1 * q2,
                q1 * p2
            );

        } else {

            Rational previous = result;

            assert(!rational_divide(a, b, &result));

            assert(result.numerator ==
            previous.numerator);

            assert(result.denominator ==
            previous.denominator);
        }
    }

    printf("100000 randomized rational trials passed.\n");
}
int main(void)
{
    Rational r;

    assert(rational_create(2, 4, &r));
    assert(r.numerator == 1);
    assert(r.denominator == 2);

    assert(rational_create(-6, 9, &r));
    assert(r.numerator == -2);
    assert(r.denominator == 3);

    assert(rational_create(0, 50, &r));
    assert(r.numerator == 0);
    assert(r.denominator == 1);

    assert(rational_create(INT64_MIN, 2, &r));
    assert(r.numerator == INT64_MIN / 2);
    assert(r.denominator == 1);

    assert(!rational_create(5, 0, &r));
    assert(!rational_create(5, -2, &r));
    assert(!rational_create(5, 2, NULL));

    printf("Rational construction tests passed.\n");
    printf("Rational size: %zu bytes\n", sizeof(Rational));
    Rational a, b, result;

    // Standard addition
    assert(rational_create(1, 2, &a));
    assert(rational_create(1, 3, &b));

    assert(rational_add(a, b, &result));
    assert(result.numerator == 5);
    assert(result.denominator == 6);

    // Standard subtraction
    assert(rational_subtract(a, b, &result));
    assert(result.numerator == 1);
    assert(result.denominator == 6);

    // Exact cancellation
    assert(rational_subtract(a, a, &result));
    assert(result.numerator == 0);
    assert(result.denominator == 1);

    // Large intermediates, representable result
    assert(rational_create(1, INT64_MAX, &a));
    assert(rational_create(INT64_MAX - 1,
                           INT64_MAX, &b));

    assert(rational_add(a, b, &result));
    assert(result.numerator == 1);
    assert(result.denominator == 1);

    // Genuine numerator overflow
    assert(rational_create(INT64_MAX, 1, &a));
    assert(rational_create(1, 1, &b));

    assert(!rational_add(a, b, &result));

    // Genuine denominator overflow
    assert(rational_create(1, INT64_MAX, &a));
    assert(rational_create(1, INT64_MAX - 1, &b));

    assert(!rational_add(a, b, &result));

    // Destination preserved following failures
    assert(result.numerator == 1);
    assert(result.denominator == 1);

    // Extreme cancellation
    assert(rational_create(INT64_MIN, 1, &a));

    assert(rational_subtract(a, a, &result));
    assert(result.numerator == 0);
    assert(result.denominator == 1);
    // Standard multiplication
    assert(rational_create(2, 3, &a));
    assert(rational_create(3, 4, &b));

    assert(rational_multiply(a, b, &result));
    assert(result.numerator == 1);
    assert(result.denominator == 2);

    // Standard division
    assert(rational_divide(a, b, &result));
    assert(result.numerator == 8);
    assert(result.denominator == 9);

    // Negative divisor
    assert(rational_create(1, 2, &a));
    assert(rational_create(-3, 4, &b));

    assert(rational_divide(a, b, &result));
    assert(result.numerator == -2);
    assert(result.denominator == 3);

    // Division by zero
    assert(rational_create(0, 1, &b));
    assert(!rational_divide(a, b, &result));

    // Destination preserved
    assert(result.numerator == -2);
    assert(result.denominator == 3);

    // Large intermediate values
    assert(rational_create(INT64_MAX, 2, &a));
    assert(rational_create(2, INT64_MAX, &b));

    assert(rational_multiply(a, b, &result));
    assert(result.numerator == 1);
    assert(result.denominator == 1);

    // Numerator overflow
    assert(rational_create(INT64_MAX, 1, &a));
    assert(rational_create(2, 1, &b));

    assert(!rational_multiply(a, b, &result));

    // Denominator overflow
    assert(rational_create(1, INT64_MAX, &a));
    assert(rational_create(1, 2, &b));

    assert(!rational_multiply(a, b, &result));

    // Extreme cancellation
    assert(rational_create(INT64_MIN, 1, &a));

    assert(rational_divide(a, a, &result));
    assert(result.numerator == 1);
    assert(result.denominator == 1);

    // Unrepresentable positive numerator
    assert(rational_create(-1, 1, &b));
    assert(!rational_divide(a, b, &result));

    // Unrepresentable positive denominator
    assert(rational_create(1, 1, &b));
    assert(!rational_divide(b, a, &result));

    // Destination preserved
    assert(result.numerator == 1);
    assert(result.denominator == 1);
    test_randomized_rational();
    printf("Rational multiplication and division tests passed.\n");

    printf("Rational arithmetic tests passed.\n");
    return 0;
}
