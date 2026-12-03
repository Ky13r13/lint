#include "rational_dimension.h"
#include <stddef.h>

RationalDimension rdim_zero(void)
{
    RationalDimension d;

    for (int i = 0; i < DIMCOUNT; i++) {
        d.exponent[i].numerator = 0;
        d.exponent[i].denominator = 1;
    }

    return d;
}
bool rdim_equal(
    RationalDimension a,
    RationalDimension b
)
{
    for (int i = 0; i < DIMCOUNT; i++) {

        if (a.exponent[i].numerator !=
            b.exponent[i].numerator ||
            a.exponent[i].denominator !=
            b.exponent[i].denominator) {

            return false;
            }
    }

    return true;
}
bool rdim_scale(
    RationalDimension a,
    Rational scalar,
    RationalDimension *result
)
{
    if (result == NULL) {
        return false;
    }

    RationalDimension temp = rdim_zero();

    for (int i = 0; i < DIMCOUNT; i++) {

        if (!rational_multiply(
            a.exponent[i],
            scalar,
            &temp.exponent[i])) {

            return false;
            }
    }

    *result = temp;

    return true;
}
bool rdim_add(
    RationalDimension a,
    RationalDimension b,
    RationalDimension *result
)
{
    if (result == NULL) {
        return false;
    }

    RationalDimension temp = rdim_zero();

    for (int i = 0; i < DIMCOUNT; i++) {

        if (!rational_add(
            a.exponent[i],
            b.exponent[i],
            &temp.exponent[i])) {

            return false;
            }
    }

    *result = temp;

    return true;
}
bool rdim_subtract(
    RationalDimension a,
    RationalDimension b,
    RationalDimension *result
)
{
    if (result == NULL) {
        return false;
    }

    RationalDimension temp = rdim_zero();

    for (int i = 0; i < DIMCOUNT; i++) {

        if (!rational_subtract(
            a.exponent[i],
            b.exponent[i],
            &temp.exponent[i])) {

            return false;
            }
    }

    *result = temp;

    return true;
}
