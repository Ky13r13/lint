#include <stdio.h>
#include <assert.h>
#include "quantity.h"


#include <stdlib.h>

static Dimension random_dimension(void)
{
    Dimension d = rdim_zero();

    for (int i = 0; i < DIMCOUNT; i++) {
        d.exponent[i].numerator = (rand() % 33) - 16;
    }

    return d;
}

static void test_randomized_algebra(void)
{
    Dimension zero = rdim_zero();

    Quantity identity = quantity_create(1.0, zero);

    srand(543);

    for (int i = 0; i < 100000; i++) {

        Quantity a = quantity_create(1.0, random_dimension());
        Quantity b = quantity_create(1.0, random_dimension());
        Quantity c = quantity_create(1.0, random_dimension());

        Quantity r1, r2, temp, inverse;

        // Closure and dimensional propagation
        assert(multiply(a, b, &r1) == QUANTITY_OK);

        for (int j = 0; j < DIMCOUNT; j++) {
            assert(r1.dimension.exponent[j].numerator ==
            a.dimension.exponent[j].numerator +
            b.dimension.exponent[j].numerator);
        }

        // Commutativity
        assert(multiply(b, a, &r2) == QUANTITY_OK);
        assert(dimension_equal(r1.dimension, r2.dimension));

        // Associativity
        assert(multiply(a, b, &temp) == QUANTITY_OK);
        assert(multiply(temp, c, &r1) == QUANTITY_OK);

        assert(multiply(b, c, &temp) == QUANTITY_OK);
        assert(multiply(a, temp, &r2) == QUANTITY_OK);

        assert(dimension_equal(r1.dimension, r2.dimension));

        // Identity
        assert(multiply(a, identity, &r1) == QUANTITY_OK);
        assert(dimension_equal(r1.dimension, a.dimension));

        // Inverse
        assert(divide(identity, a, &inverse) == QUANTITY_OK);
        assert(multiply(a, inverse, &r1) == QUANTITY_OK);
        assert(dimension_equal(r1.dimension, zero));

        // Dimensional cancellation
        assert(divide(a, a, &r1) == QUANTITY_OK);
        assert(dimension_equal(r1.dimension, zero));
    }

    printf("100000 randomized algebra trials passed.\n");
}
int main(void)
{
    Dimension zero = rdim_zero();

    Dimension mass = dimension_from_integers((int64_t[DIMCOUNT]){[MASS] = 1});

    Dimension length = dimension_from_integers((int64_t[DIMCOUNT]){[LENGTH] = 1});

    Dimension time = dimension_from_integers((int64_t[DIMCOUNT]){[TIME] = 1});

    Quantity a = quantity_create(1.0, mass);
    Quantity b = quantity_create(1.0, length);
    Quantity c = quantity_create(1.0, time);
    Quantity identity = quantity_create(1.0, zero);

    Quantity r1, r2, temp, inverse;

    // Closure
    Dimension expected = dimension_from_integers((int64_t[DIMCOUNT]){
            [MASS] = 1,
            [LENGTH] = 1
        });

    assert(multiply(a, b, &r1) == QUANTITY_OK);
    assert(dimension_equal(r1.dimension, expected));

    // Commutativity
    assert(multiply(b, a, &r2) == QUANTITY_OK);
    assert(dimension_equal(r1.dimension, r2.dimension));

    // Associativity: (a * b) * c
    assert(multiply(a, b, &temp) == QUANTITY_OK);
    assert(multiply(temp, c, &r1) == QUANTITY_OK);

    // Associativity: a * (b * c)
    assert(multiply(b, c, &temp) == QUANTITY_OK);
    assert(multiply(a, temp, &r2) == QUANTITY_OK);

    assert(dimension_equal(r1.dimension, r2.dimension));

    // Identity
    assert(multiply(a, identity, &r1) == QUANTITY_OK);
    assert(dimension_equal(r1.dimension, a.dimension));

    // Inverse
    assert(divide(identity, a, &inverse) == QUANTITY_OK);
    assert(multiply(a, inverse, &r1) == QUANTITY_OK);
    assert(dimension_equal(r1.dimension, zero));
    test_randomized_algebra();
    printf("All dimensional algebra tests passed.\n");

    return 0;
}
