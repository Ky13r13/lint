#include "shared_dimension.h"
#include <stddef.h>

__extension__ typedef __int128 WideInt;

static WideInt wide_gcd(WideInt a, WideInt b)
{
    while (b != 0) {
        WideInt remainder = a % b;

        a = b;
        b = remainder;
    }

    return a;
}
static bool sdim_reduce(
    WideInt numerator[DIMCOUNT],
    WideInt denominator,
    SharedRationalDimension *result
)
{
    if (result == NULL || denominator <= 0) {
        return false;
    }

    WideInt divisor = denominator;

    for (int i = 0; i < DIMCOUNT; i++) {

        WideInt magnitude = numerator[i] < 0
        ? -numerator[i]
        : numerator[i];

        divisor = wide_gcd(divisor, magnitude);
    }

    denominator /= divisor;

    if (denominator > INT64_MAX) {
        return false;
    }

    SharedRationalDimension temp;

    temp.denominator = (int64_t)denominator;

    for (int i = 0; i < DIMCOUNT; i++) {

        WideInt reduced = numerator[i] / divisor;

        if (reduced > INT64_MAX ||
            reduced < INT64_MIN) {
            return false;
            }

            temp.numerator[i] = (int64_t)reduced;
    }

    *result = temp;

    return true;
}
SharedRationalDimension sdim_zero(void)
{
    SharedRationalDimension d = {
        .denominator = 1
    };

    return d;
}

bool sdim_create(
    const int64_t numerator[DIMCOUNT],
    int64_t denominator,
    SharedRationalDimension *result
)
{
    if (numerator == NULL) {
        return false;
    }

    WideInt wide[DIMCOUNT];

    for (int i = 0; i < DIMCOUNT; i++) {
        wide[i] = numerator[i];
    }

    return sdim_reduce(wide, denominator, result);
}
bool sdim_equal(
    SharedRationalDimension a,
    SharedRationalDimension b
)
{
    if (a.denominator != b.denominator) {
        return false;
    }

    for (int i = 0; i < DIMCOUNT; i++) {

        if (a.numerator[i] != b.numerator[i]) {
            return false;
        }
    }

    return true;
}
bool sdim_add(
    SharedRationalDimension a,
    SharedRationalDimension b,
    SharedRationalDimension *result
)
{
    if (a.denominator <= 0 ||
        b.denominator <= 0) {
        return false;
        }

        WideInt numerator[DIMCOUNT];

    WideInt denominator =
    (WideInt)a.denominator * b.denominator;

    for (int i = 0; i < DIMCOUNT; i++) {

        numerator[i] =
        (WideInt)a.numerator[i] * b.denominator +
        (WideInt)b.numerator[i] * a.denominator;
    }

    return sdim_reduce(
        numerator,
        denominator,
        result
    );
}
bool sdim_subtract(
    SharedRationalDimension a,
    SharedRationalDimension b,
    SharedRationalDimension *result
)
{
    if (a.denominator <= 0 ||
        b.denominator <= 0) {
        return false;
        }

        WideInt numerator[DIMCOUNT];

    WideInt denominator =
    (WideInt)a.denominator * b.denominator;

    for (int i = 0; i < DIMCOUNT; i++) {

        numerator[i] =
        (WideInt)a.numerator[i] * b.denominator -
        (WideInt)b.numerator[i] * a.denominator;
    }

    return sdim_reduce(
        numerator,
        denominator,
        result
    );
}
bool sdim_scale(
    SharedRationalDimension a,
    Rational scalar,
    SharedRationalDimension *result
)
{
    if (a.denominator <= 0 ||
        scalar.denominator <= 0) {
        return false;
        }

        WideInt numerator[DIMCOUNT];

    WideInt denominator =
    (WideInt)a.denominator *
    scalar.denominator;

    for (int i = 0; i < DIMCOUNT; i++) {

        numerator[i] =
        (WideInt)a.numerator[i] *
        scalar.numerator;
    }

    return sdim_reduce(
        numerator,
        denominator,
        result
    );
}
