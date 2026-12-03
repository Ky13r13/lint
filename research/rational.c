#include "rational.h"
#include <stddef.h>
__extension__ typedef __int128 WideInt;
static uint64_t gcd(uint64_t a, uint64_t b)
{
    while (b != 0) {
        uint64_t remainder = a % b;

        a = b;
        b = remainder;
    }

    return a;
}

bool rational_create(
    int64_t numerator,
    int64_t denominator,
    Rational *result
)
{
    if (result == NULL || denominator <= 0) {
        return false;
    }

    uint64_t magnitude;

    if (numerator < 0) {
        magnitude = (uint64_t)(-(numerator + 1)) + 1;
    } else {
        magnitude = (uint64_t)numerator;
    }

    uint64_t divisor = gcd(
        magnitude,
        (uint64_t)denominator
    );

    result->numerator = numerator / (int64_t)divisor;
    result->denominator = denominator / (int64_t)divisor;

    return true;
}
static WideInt wide_gcd(WideInt a, WideInt b)
{
    while (b != 0) {
        WideInt remainder = a % b;

        a = b;
        b = remainder;
    }

    return a;
}
static bool rational_reduce_wide(
    WideInt numerator,
    WideInt denominator,
    Rational *result
)
{
    if (result == NULL || denominator <= 0) {
        return false;
    }

    WideInt magnitude =
    numerator < 0 ? -numerator : numerator;

    WideInt divisor = wide_gcd(
        magnitude,
        denominator
    );

    numerator /= divisor;
    denominator /= divisor;

    if (numerator > INT64_MAX ||
        numerator < INT64_MIN ||
        denominator > INT64_MAX) {

        return false;
        }

        result->numerator = (int64_t)numerator;
    result->denominator = (int64_t)denominator;

    return true;
}
bool rational_add(
    Rational a,
    Rational b,
    Rational *result
)
{
    if (a.denominator <= 0 ||
        b.denominator <= 0) {
        return false;
        }

        WideInt numerator =
        (WideInt)a.numerator * b.denominator +
        (WideInt)b.numerator * a.denominator;

    WideInt denominator =
    (WideInt)a.denominator * b.denominator;

    return rational_reduce_wide(
        numerator,
        denominator,
        result
    );
}
bool rational_subtract(
    Rational a,
    Rational b,
    Rational *result
)
{
    if (a.denominator <= 0 ||
        b.denominator <= 0) {
        return false;
        }

        WideInt numerator =
        (WideInt)a.numerator * b.denominator -
        (WideInt)b.numerator * a.denominator;

    WideInt denominator =
    (WideInt)a.denominator * b.denominator;

    return rational_reduce_wide(
        numerator,
        denominator,
        result
    );
}
bool rational_multiply(
    Rational a,
    Rational b,
    Rational *result
)
{
    if (a.denominator <= 0 ||
        b.denominator <= 0) {
        return false;
        }

        WideInt numerator =
        (WideInt)a.numerator * b.numerator;

    WideInt denominator =
    (WideInt)a.denominator * b.denominator;

    return rational_reduce_wide(
        numerator,
        denominator,
        result
    );
}
bool rational_divide(
    Rational a,
    Rational b,
    Rational *result
)
{
    if (a.denominator <= 0 ||
        b.denominator <= 0 ||
        b.numerator == 0) {
        return false;
        }

        WideInt numerator =
        (WideInt)a.numerator * b.denominator;

    WideInt denominator =
    (WideInt)a.denominator * b.numerator;

    if (denominator < 0) {
        numerator = -numerator;
        denominator = -denominator;
    }

    return rational_reduce_wide(
        numerator,
        denominator,
        result
    );
}
