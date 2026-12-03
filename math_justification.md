# Lint — Mathematical Justification of Dimensional Arithmetic and Representation

**Date:** December 2, 2026  
**Status:** Experimental development  
**Implementation:** C17 with GCC extensions

---

## Abstract

The objective of this development period was to establish and validate the mathematical infrastructure underlying Lint, a programming language designed around intrinsic dimensional consistency and numerical integrity.

Development began with the completion of scalar arithmetic using integer dimensional exponents. Algebraic properties, representational boundaries, and floating-point limitations were subsequently investigated. Integer exponentiation was introduced, exposing the need for a more general dimensional space.

Two alternative rational dimensional representations were developed and validated: independent rational exponents and a shared rational denominator.

The implementations prioritize mathematical consistency, exact dimensional equality, explicit computational failure, and memory efficiency.

## 1. Fundamental Quantity Representation

A numerical quantity is defined as an ordered pair:

$$q=(v,\mathbf{d})$$

where the magnitude $v$ belongs to the real numbers in the mathematical model, and the dimensional vector initially belongs to:

$$\mathcal{D}=\mathbb{Z}^7$$

The seven components correspond to the fundamental SI dimensions:

$$\mathbf{d}=(d_M,d_L,d_T,d_I,d_\Theta,d_N,d_J)$$

The magnitude and dimension are independent properties. Consequently, a zero magnitude does not imply a dimensionless quantity.

A dimensionless quantity is defined by:

$$\mathbf{d}=\mathbf{0}$$

The initial computational representation consists of a binary64 magnitude and seven signed 64-bit dimensional exponents.

| Component | Storage |
|---|---:|
| Magnitude | 8 bytes |
| Dimensional vector | 56 bytes |
| Total quantity | 64 bytes |

This representation provides a simple, measurable baseline for subsequent architectural investigations.

## 2. Scalar Arithmetic

The four fundamental arithmetic operations were implemented according to explicitly defined dimensional transformation rules.

Let:

$$q_a=(a,\mathbf{d}_a),\quad q_b=(b,\mathbf{d}_b)$$

### 2.1 Addition and Subtraction

Addition and subtraction are defined only when the dimensional vectors are identical.

$$q_a\pm q_b=(a\pm b,\mathbf{d}_a)$$

Subject to:

$$\mathbf{d}_a=\mathbf{d}_b$$

This requirement enforces Axiom 1.3, preventing physically inconsistent quantities from being combined.

The resulting dimension remains unchanged, satisfying Axiom 1.4.

In particular:

$$q-q=(0,\mathbf{d})$$

The dimensional vector is preserved even when the resulting magnitude is zero.

### 2.2 Multiplication

Multiplication is defined as:

$$q_aq_b=(ab,\mathbf{d}_a+\mathbf{d}_b)$$

The dimensional transformation follows directly from the laws of exponents:

$$x^mx^n=x^{m+n}$$

For example:

$$M(LT^{-2})=MLT^{-2}$$

Force emerges naturally from multiplication of mass and acceleration without requiring a predefined force type.

This demonstrates that derived physical dimensions can be inferred from mathematical operations.

### 2.3 Division

Division is defined as:

$$\frac{q_a}{q_b}=\left(\frac{a}{b},\mathbf{d}_a-\mathbf{d}_b\right)$$

Subject to:

$$b\neq0$$

The dimensional transformation follows from:

$$\frac{x^m}{x^n}=x^{m-n}$$

Division also enables dimensional cancellation:

$$\frac{\mathbf{q}}{\mathbf{q}}=(1,\mathbf{0})$$

for a quantity with nonzero magnitude.

### 2.4 Error Handling

Arithmetic operations return a `QuantityCheck` status independently of their numerical result.

This separates computational validity from numerical magnitude. A legitimate zero-valued result cannot be confused with a failed operation.

Results are assigned to the destination only after all required validations succeed. Consequently, failed operations preserve the previous destination quantity.

This behavior establishes a transactional property for individual arithmetic operations.

## 3. Algebraic Validation

Axiom 1.2 establishes that dimensions form an additive abelian group.

The mathematical dimensional space:

$$\mathcal{D}=(\mathbb{Z}^7,+)$$

satisfies the following properties.

| Property | Mathematical invariant |
|---|---|
| Closure | $\mathbf{a}+\mathbf{b}\in\mathcal{D}$ |
| Associativity | $(\mathbf{a}+\mathbf{b})+\mathbf{c}=\mathbf{a}+(\mathbf{b}+\mathbf{c})$ |
| Commutativity | $\mathbf{a}+\mathbf{b}=\mathbf{b}+\mathbf{a}$ |
| Identity | $\mathbf{a}+\mathbf{0}=\mathbf{a}$ |
| Inverse | $\mathbf{a}+(-\mathbf{a})=\mathbf{0}$ |

These properties were validated through deterministic tests and 100,000 randomized dimensional trials.

Magnitudes were deliberately restricted to unity during these experiments to isolate dimensional algebra from floating-point rounding.

### 3.1 Computational Restrictions

The mathematical dimensional space contains infinitely many integers. The computational representation does not.

Signed 64-bit integers restrict each dimensional exponent to:

$$-2^{63}\leq d_i\leq2^{63}-1$$

Therefore, the implemented dimensional space is:

$$\mathcal{D}_{machine}=\left([-2^{63},2^{63}-1]\cap\mathbb{Z}\right)^7$$

This bounded space is not itself an additive group because closure and inverses cannot be guaranteed at its representational boundaries.

For example:

$$(2^{63}-1)+1=2^{63}$$

is mathematically valid but computationally unrepresentable.

The implementation preserves the underlying mathematical model by explicitly rejecting unrepresentable results rather than permitting integer overflow.

### 3.2 Checked Integer Arithmetic

Signed integer overflow constitutes undefined behavior in C.

For addition, overflow is detected before evaluating the arithmetic operation.

For positive $b$:

$$a+b>MAX\iff a>MAX-b$$

For negative $b$:

$$a+b<MIN\iff a<MIN-b$$

Equivalent checks were implemented independently for subtraction.

Independent subtraction is necessary because negating `INT64_MIN` is itself unrepresentable, even when the final subtraction result would be valid.

For example:

$$-2^{63}-(-2^{63})=0$$

The operation must succeed despite the extreme operands.

This establishes a general implementation principle: representational failure should depend on whether the required result can be represented, rather than whether an operand is extreme.

## 4. Floating-Point Boundary Investigation

The numerical magnitude is currently represented using IEEE 754 binary64 arithmetic.

Binary64 provides 53 bits of significand precision, including the implicit leading bit for normal numbers.

Its unit roundoff under round-to-nearest is:

$$u=2^{-53}\approx1.11022\times10^{-16}$$

Under appropriate conditions, the standard floating-point error model is:

$$\operatorname{fl}(a\circ b)=(a\circ b)(1+\delta)$$

where:

$$|\delta|\leq u$$

This model does not generally provide the same relative error guarantee for subnormal results.

### 4.1 Numerical Validation Policy

The current implementation detects and rejects:

- Nonfinite numerical operands.
- Nonfinite arithmetic results.
- Division by zero.
- Multiplication and division of nonzero quantities that round entirely to zero.

Nonzero subnormal results remain permissible.

Numerical boundary testing validated behavior involving maximum finite magnitudes, subnormal numbers, overflow, underflow to zero, NaN, and infinity.

### 4.2 Loss of Numerical Information

A computationally representable result is not necessarily an accurate result.

Consider:

$$(10^{16}+1)-10^{16}$$

The exact mathematical result is:

$$1$$

However, binary64 evaluation under round-to-nearest produces:

$$\operatorname{fl}(10^{16}+1)=10^{16}$$

and therefore:

$$\operatorname{fl}(10^{16}-10^{16})=0$$

The relative error in the final result is 100%, despite both operations producing finite, representable values.

The existing implementation does not identify this failure.

This establishes the need for future research into rounding-error propagation, compensated arithmetic, numerical stability, and adaptive precision.

Dimensional correctness and numerical accuracy must therefore be treated as independent requirements.

## 5. Integer Exponentiation

Exponentiation was implemented according to:

$$q^n=(v^n,n\mathbf{d}),\qquad n\in\mathbb{Z}$$

Unlike multiplication and division, exponentiation performs scalar multiplication of the dimensional vector.

For example:

$$(3L)^2=9L^2$$

### 5.1 Exponentiation by Squaring

Direct repeated multiplication requires a number of operations proportional to the exponent:

$$T(n)=O(|n|)$$

Exponentiation by squaring exploits:

$$x^{2k}=(x^k)^2$$

$$x^{2k+1}=x(x^k)^2$$

The exponent is decomposed into its binary representation:

$$n=\sum_{i=0}^{k}b_i2^i$$

Therefore:

$$x^n=\prod_{i=0}^{k}x^{b_i2^i}$$

This reduces computational complexity to:

$$T(n)=O(\log|n|)$$

For example:

$$x^{13}=x^8x^4x$$

The implementation reuses the existing multiplication and division functions, retaining dimensional overflow detection and numerical validity checks.

Negative exponents are evaluated using the reciprocal:

$$x^{-n}=\left(\frac{1}{x}\right)^n$$

The implementation also avoids signed overflow when processing `INT64_MIN` as an exponent.

Exponentiation by squaring improves computational efficiency but does not eliminate floating-point error or guarantee correctly rounded results.

The rejection of $0^0$ is a provisional language policy rather than a universal mathematical requirement.

## 6. Expansion of the Dimensional Space

Integer dimensional exponents cannot represent every physically meaningful transformation.

Consider:

$$\sqrt{L}=L^{1/2}$$

or the dimensions of a fracture mechanics stress intensity factor:

$$ML^{-1/2}T^{-2}$$

Neither is representable within $\mathbb{Z}^7$.

Consequently, an alternative dimensional space was investigated:

$$\boxed{\mathcal{D}=\mathbb{Q}^7}$$

This preserves the additive abelian group properties while allowing exact rational scalar transformations.

Unlike $\mathbb{Z}^7$, this space also forms a vector space over $\mathbb{Q}$.

A dimensional transformation can therefore be generalized to:

$$\mathbf{d}'=r\mathbf{d},\qquad r\in\mathbb{Q}$$

This provides the mathematical foundation for fractional exponentiation.

The rational space does not include irrational dimensional exponents. Whether such exponents should be supported remains unresolved.

## 7. Exact Rational Arithmetic

Floating-point dimensional exponents were not selected for the experimental implementations because approximate equality would weaken the guarantees established by Axiom 1.3.

A rational exponent is instead represented as:

$$r=\frac{p}{q},\qquad p,q\in\mathbb{Z}$$

Subject to the canonical invariants:

$$q>0$$

$$\gcd(|p|,q)=1$$

These conditions provide a unique representation for every representable rational number.

For example:

$$\frac{2}{4}=\frac{3}{6}=\frac{1}{2}$$

All equivalent representations reduce to the same numerator and denominator.

### 7.1 Canonical Reduction

Euclid's algorithm was implemented to determine the greatest common divisor:

$$\gcd(a,b)=\gcd(b,a\bmod b)$$

with the terminating condition:

$$\gcd(a,0)=a$$

The rational representation is reduced by:

$$p'=\frac{p}{g},\qquad q'=\frac{q}{g}$$

where:

$$g=\gcd(|p|,q)$$

Canonical reduction allows exact equality testing through direct integer comparison.

No floating-point tolerance or cross-multiplication is required for equality between canonical rational numbers.

### 7.2 Rational Operations

The four rational arithmetic operations were implemented as follows:

$$\frac{a}{b}+\frac{c}{d}=\frac{ad+bc}{bd}$$

$$\frac{a}{b}-\frac{c}{d}=\frac{ad-bc}{bd}$$

$$\frac{a}{b}\frac{c}{d}=\frac{ac}{bd}$$

$$\frac{a/b}{c/d}=\frac{ad}{bc}$$

Each result is canonically reduced before being returned.

Division additionally requires $c\neq0$.

Deterministic boundary tests and 100,000 randomized rational trials were completed successfully.

## 8. Extended Intermediate Arithmetic

Direct rational arithmetic introduces a distinction between intermediate and final representability.

Consider:

$$\frac{1}{2^{63}-1}+\frac{2^{63}-2}{2^{63}-1}=1$$

The final result is representable using signed 64-bit integers.

However, the unreduced denominator is:

$$(2^{63}-1)^2$$

which exceeds the storage capacity of `int64_t`.

To prevent premature rejection, signed 128-bit intermediate arithmetic was introduced through GCC's `__int128` extension.

### 8.1 Justification of Intermediate Capacity

For signed 64-bit numerators:

$$|p|\leq2^{63}$$

and positive signed 64-bit denominators:

$$1\leq q\leq2^{63}-1$$

The absolute magnitude of a numerator-denominator product is bounded by:

$$|pq|\leq2^{63}(2^{63}-1)$$

For rational addition or subtraction, the intermediate numerator is bounded by:

$$|p_1q_2\pm p_2q_1|\leq2^{127}-2^{64}$$

This remains within the signed 128-bit representational range.

Numerator multiplication is bounded by:

$$|p_1p_2|\leq2^{126}$$

Thus, the intermediate products and sums required by the implemented rational operations fit within signed 128-bit arithmetic.

### 8.2 Reduction Before Representability Testing

The implementation follows this sequence:

1. Expand operands into a wider intermediate representation.
2. Perform exact arithmetic.
3. Canonically reduce the result.
4. Check whether the reduced result fits within the permanent representation.
5. Return the result or report failure.

This permits exact computation with temporary 128-bit values while retaining permanent 64-bit numerator and denominator storage.

The strategy establishes a broader research principle for Lint:

**Intermediate computational precision need not equal permanent storage precision.**

This principle may later be applicable to floating-point arithmetic, matrix multiplication, and numerical linear algebra.

## 9. Independent Rational Dimensional Representation

The first experimental dimensional representation assigns an independent rational number to each dimensional exponent.

$$\mathbf{d}=\left[\frac{p_1}{q_1},\frac{p_2}{q_2},\ldots,\frac{p_7}{q_7}\right]$$

Each rational number requires two signed 64-bit integers.

The dimensional storage requirement is therefore:

$$7(8+8)=112\text{ bytes}$$

Including the magnitude:

$$112+8=120\text{ bytes}$$

This representation supports exact dimensional addition, subtraction, equality, and rational scaling.

For example:

$$L^{1/2}L^{1/3}=L^{5/6}$$

because:

$$\frac12+\frac13=\frac56$$

The primary advantage is that each dimensional exponent has independent representational capacity.

The primary disadvantage is increased memory consumption.

Compared with the original 64-byte quantity, the projected quantity size increases by:

$$\frac{120-64}{64}\times100=87.5\%$$

The independent rational dimensional representation passed its deterministic validation tests.

## 10. Shared Rational Denominator Representation

A second experimental representation was developed to reduce dimensional storage.

Instead of seven independent denominators, the entire dimensional vector shares one denominator.

$$\mathbf{d}=\frac{1}{q}[p_1,p_2,\ldots,p_7]$$

For example:

$$\left[\frac12,\frac13,-1,0,0,0,0\right]=\frac16[3,2,-6,0,0,0,0]$$

This representation exploits the fact that any finite vector of rational numbers can be expressed using a common denominator in exact mathematics.

### 10.1 Common Denominator Existence

Given independent rational denominators:

$$q_1,q_2,\ldots,q_7$$

A common denominator exists through their least common multiple:

$$q=\operatorname{lcm}(q_1,q_2,\ldots,q_7)$$

Each numerator can then be transformed according to:

$$n_i=p_i\frac{q}{q_i}$$

Therefore:

$$\frac{p_i}{q_i}=\frac{n_i}{q}$$

The shared representation is mathematically equivalent to the independent representation when the required denominator and numerators are computationally representable.

### 10.2 Global Canonical Reduction

Because all dimensional components share the same denominator, reduction must occur across the entire vector.

Define:

$$g=\gcd(q,|p_1|,|p_2|,\ldots,|p_7|)$$

The canonical representation is:

$$\mathbf{d}=\frac{1}{q/g}\left[\frac{p_1}{g},\ldots,\frac{p_7}{g}\right]$$

The canonical invariants become:

$$q>0$$

$$\gcd(q,|p_1|,\ldots,|p_7|)=1$$

The dimensionless vector consequently has the unique canonical representation:

$$\mathbf{0}=\frac{[0,0,0,0,0,0,0]}{1}$$

Canonical representation permits exact dimensional equality through comparison of the shared denominator and all seven numerators.

### 10.3 Shared Dimensional Operations

For two dimensional vectors:

$$\mathbf{d}_a=\frac{\mathbf{a}}{q_a},\qquad \mathbf{d}_b=\frac{\mathbf{b}}{q_b}$$

Addition and subtraction become:

$$\mathbf{d}_a\pm\mathbf{d}_b=\frac{q_b\mathbf{a}\pm q_a\mathbf{b}}{q_aq_b}$$

Scaling by a rational number becomes:

$$\frac{p}{q}\mathbf{d}_a=\frac{p\mathbf{a}}{qq_a}$$

Extended intermediate arithmetic is again used before global canonical reduction.

### 10.4 Memory Efficiency

The shared representation requires seven numerators and one denominator.

$$8(8)=64\text{ bytes}$$

Including the numerical magnitude:

$$64+8=72\text{ bytes}$$

Compared with independent rational dimensional storage, the reduction is:

$$\frac{112-64}{112}\times100\approx42.86\%$$

Compared with the original quantity representation, the projected memory increase is only:

$$\frac{72-64}{64}\times100=12.5\%$$

### 10.5 Representational Limitations

Although mathematically equivalent over unrestricted rational numbers, the two rational representations are not computationally equivalent under bounded storage.

Consider two denominators:

$$q_1=2^{63}-1,\qquad q_2=2^{63}-2$$

Because consecutive integers are coprime:

$$\gcd(q_1,q_2)=1$$

Their least common multiple is:

$$\operatorname{lcm}(q_1,q_2)=q_1q_2$$

This exceeds the maximum representable signed 64-bit denominator.

The independent representation can store both fractions. The shared representation cannot store their combination.

Shared numerators can also exceed representational limits even when the common denominator remains representable.

The shared representation therefore exchanges some representational capacity for memory efficiency.

The experimental implementation passed its deterministic validation tests, including rejection of unrepresentable common denominators.

## 11. Comparative Architectural Analysis

| Property | Integer | Independent rational | Shared rational |
|---|---:|---:|---:|
| Mathematical space | $\mathbb{Z}^7$ | $\mathbb{Q}^7$ | $\mathbb{Q}^7$ |
| Dimension storage | 56 B | 112 B | 64 B |
| Projected quantity storage | 64 B | 120 B | 72 B |
| Exact dimensional equality | Yes | Yes | Yes |
| Fractional dimensions | No | Yes | Yes |
| Independent denominator capacity | N/A | Yes | No |
| Canonical reduction required | No | Yes | Yes |
| Extended intermediate arithmetic | Not required for current basic operations | Yes | Yes |

Projected memory consumption for one million quantities:

| Representation | Memory |
|---|---:|
| Integer | 64 MB |
| Independent rational | 120 MB |
| Shared rational | 72 MB |

These estimates exclude allocation overhead and assume dimensional metadata is stored separately for every quantity.

For future homogeneous matrices, dimensional metadata could instead be stored once per matrix, potentially reducing memory requirements substantially.

No comparative execution-time benchmark has yet been conducted. Consequently, memory efficiency alone is insufficient to justify a final architectural selection.

## 12. Validation Summary

| Experiment | Result |
|---|---|
| Scalar arithmetic tests | Passed |
| Deterministic dimensional algebra | Passed |
| 100,000 randomized dimensional trials | Passed |
| Integer dimensional boundary tests | Passed |
| Floating-point numerical boundary tests | Passed |
| Integer exponentiation tests | Passed |
| Rational construction tests | Passed |
| Rational arithmetic tests | Passed |
| 100,000 randomized rational trials | Passed |
| Independent rational dimensional tests | Passed |
| Shared rational dimensional tests | Passed |
| Comparative randomized dimensional testing | Pending |
| Performance benchmarking | Pending |

Undefined Behavior Sanitizer was incorporated into the development and testing procedure to identify computational behavior that could violate the assumptions of the mathematical implementation.

Passing these tests provides experimental evidence of correctness within the tested domains. It does not constitute an exhaustive proof of implementation correctness.

## 13. Established Design Principles

The following implementation principles emerged from this development period:

1. **Dimensional integrity:** Dimensional transformations must follow explicitly defined mathematical rules.
2. **Exact dimensional equality:** Dimensional compatibility should not depend on floating-point tolerances.
3. **Explicit representational failure:** Computational limitations must be identified rather than silently accepted.
4. **Canonical representation:** Mathematically equivalent dimensions should possess identical internal representations.
5. **Intermediate precision:** Temporary computational representations may exceed permanent storage precision.
6. **Failure preservation:** An unsuccessful operation must not alter its destination.
7. **Experimental architectural selection:** Representations must be evaluated through mathematical analysis and measurable computational behavior.

## 14. Remaining Research

Several fundamental questions remain unresolved:

- Comparative computational performance of independent and shared rational dimensions.
- Frequency of representational failures under realistic engineering workloads.
- Potential hybrid integer-rational representations.
- Portability of extended integer arithmetic beyond GCC-supported architectures.
- Enforcement of canonical dimensional invariants throughout the public interface.
- Fractional exponentiation of numerical magnitudes.
- Irrational dimensional exponents and their mathematical interpretation.
- Floating-point error detection and propagation.
- Adaptive intermediate precision.
- Dimensional metadata storage for vectors and matrices.

The rational dimensional implementations remain experimental and have not replaced the original integer-based quantity engine.

## 15. Conclusion

This development period established the initial mathematical infrastructure for Lint and experimentally investigated extending dimensional arithmetic from integer to rational exponent spaces.

The original integer representation provides simplicity and computational efficiency but cannot represent fractional physical dimensions.

Independent rational exponents provide greater representational flexibility at a significant memory cost.

The shared rational denominator representation substantially reduces that memory cost while retaining exact dimensional arithmetic for representable results.

All three representations now provide a basis for controlled comparative experiments.

A final architectural decision should follow quantitative benchmarking of execution time, memory consumption, representational capacity, and correctness.

The overarching objective remains unchanged: mathematical consistency shall determine the behavior of the language, while computational limitations shall be explicitly identified and experimentally investigated.
