### Axioms


# 1.1

Every numerical quantity has a dimension

A dimensionless quantity has a zero dimensional vector 



# 1.2

Dimensions form an additive abelian group in Q vector space

# 1.3 

Dimensional consistency is mandatory, operations in this language must be defined and undefined operations must produce errors with no implicit dimensional conversions. Unit conversions are not dimensional conversions.

# 1.4

Dimensions propagate through operations and remain invariant unless acted upon by an operator with explicitly defined dimensional transformation rules.

# Researching...

The dimensional space must represent physically and mathematically valid dimensional transformations. Computational representations shall maximize accuracy and efficiency within hardware constraints, and representational failures must be explicitly identified.

How can we use this language to improve fp representations across operations.

Investigate the representational limits of native hardware arithmetic.

Investigate the propagation and accumulation of floating-point errors.

Determine whether numerical error can be an intrinsic property of a numerical object.

Investigate mathematically equivalent expression transformations that improve numerical stability.

Investigate adaptive precision and error compensation without unnecessarily increasing memory consumption.

Establish measurable criteria for numerical accuracy, computational efficiency, and representational failure.

Investigate the application of these methods to numerical linear algebra.

## Operational accuracy contract

- Dimensions are seven exact rational exponents. Each reduced numerator and positive denominator must fit int64_t. Inputs to the C API must use canonical fractions, including 0/1. Construct dimensionless values with rdim_zero(). Use dimension_from_integers() to migrate integer arrays. The compiler and scalar engine share this representation. A dimension overflow fails before writing the result. Exponents, indices and read sizes in source require decimal integer tokens with a separate optional minus for powers.
- Magnitudes use binary64 with round-to-nearest, ties-to-even, gradual underflow, and strict floating-point evaluation. Use the default build flags without reassociation, excess precision or flush-to-zero. The build checks the double format and rejects fast-math. The caller is responsible for the rounding environment.
- Under those conditions, each basic finite addition, subtraction, multiplication and division rounds once to the nearest representable value. For normal results the relative rounding bound is 2^-53. For subnormal results the absolute rounding bound is 2^-1075. Nonfinite magnitudes, division by zero, zero to power zero and checked nonzero products or quotients rounded to zero are errors. Scalar operations leave their destination intact on failure. Generated programs terminate with a diagnostic. Unit conversion uses the stored binary approximation of the scale.
- Dot and matrix products compensate summation of rounded products. The scalar bound applies per basic operation. Cancellation, product rounding and intermediate range errors preclude a uniform relative bound for a whole expression. The optional deferred scale changes rounding and failure order. Transcendental functions depend on the platform math library. Printed decimal output uses six significant digits by default.
- make test checks full-precision kernel values before formatting. Exact dyadic fixtures and the cancellation witness must match exactly. Orthogonal angle fixtures across powers of two from -1000 to 1000 must lie within 2 DBL_EPSILON radians of the binary64 reference for pi/2. These tolerances describe the tested cases.
