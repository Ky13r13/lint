#ifndef LINT_PRECISION_H
#define LINT_PRECISION_H
#include <float.h>

#if defined(__FAST_MATH__) || (defined(__FINITE_MATH_ONLY__) && __FINITE_MATH_ONLY__)
#error "Lint requires finite checks and ordered floating-point operations"
#endif
_Static_assert(FLT_RADIX == 2 && DBL_MANT_DIG == 53 && DBL_MAX_EXP == 1024 &&
               DBL_MIN_EXP == -1021 && sizeof(double) == 8,
               "Lint requires binary64 double");
#endif
