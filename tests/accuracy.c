#include "../src/kernels.h"
#include <assert.h>
#include <float.h>
#include <fenv.h>

int main(void)
{
    assert(fegetround() == FE_TONEAREST);
    assert(checked_product(DBL_MIN, 0.5) == 0x1p-1023);
    assert(checked_quotient(DBL_TRUE_MIN, 1) == DBL_TRUE_MIN);

    /* Each exact dyadic answer has a bounded integer numerator. */
    double x[129], y[129 * 3], result[3], column[129];
    for (int i = 0; i < 129; i++) {
        x[i] = (i % 17 - 8) / 16.0;
        for (int j = 0; j < 3; j++)
            y[3*i+j] = ((i + j) % 13 - 6) / 32.0;
    }
    packed_matrix_product(x, y, result, 1, 129, 3, column);
    for (int j = 0; j < 3; j++) {
        int numerator = 0;
        for (int i = 0; i < 129; i++)
            numerator += (i % 17 - 8) * ((i+j) % 13 - 6);
        assert(result[j] == numerator / 512.0);
        assert(inner_product(x, y+j, 129, 3) == result[j]);
    }

    const double cancel[] = {1e16, 1, -1e16};
    const double ones[] = {1, 1, 1};
    assert(inner_product(cancel, ones, 3, 1) == 1);
    for (int k = -1000; k <= 1000; k += 100) {
        double a[] = {ldexp(1, k), 0, 0};
        double b[] = {0, ldexp(1, -k), 0};
        assert(fabs(angle3(a,b) - 0x1.921fb54442d18p+0) <= 2 * DBL_EPSILON);
    }
    double h = sqrt(0.5);
    double quarter_turn[] = {h, 0, 0, h};
    double opposite_sign[] = {-h, 0, 0, -h};
    double expected[] = {0,1,0, -1,0,0, 0,0,1};
    double rotation[9], equivalent[9];
    quaternion_matrix(quarter_turn, rotation);
    quaternion_matrix(opposite_sign, equivalent);
    for (int i = 0; i < 9; i++) {
        assert(fabs(rotation[i] - expected[i]) <= 4 * DBL_EPSILON);
        assert(rotation[i] == equivalent[i]);
    }
    puts("Binary64 accuracy checks passed.");
}
