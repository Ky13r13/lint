## Lint 

# Lint is a programming language I am developing to buiild my skills in C and compiler theory 

It's goal is to define dimensions as types and aid in dimensional analysis, and I am hoping to explore numerical accuracy in linear algebra and matrix operations 




## Experimental matrix compiler

Build with GNU make and a C17 compiler supporting 128-bit integer intermediates for the existing rational implementation. Run the knee-marker example from the repository root.

```sh
make test
build/lintc examples/knee.lnt -o build/knee.c
cc -std=c17 -O2 -Isrc build/knee.c -lm -o build/knee
build/knee < examples/knee_markers.txt
```

The compiler assigns one exact seven-axis rational dimension to a homogeneous matrix. It reuses the independent rational representation during type checking. Generated C stores row-major doubles. The scalar library uses the same RationalDimension type. Initialize dimensions with rdim_zero() or dimension_from_integers() and construct fractional exponents with rational_create(). Rebuild C clients because the layout changed. Angles use the dimensionless SI convention in this frontend. `angle` returns radians, `deg` scales degrees to radians, and trig accepts dimensionless inputs. Printed dimension `1` includes radians.

| Expression | Compile-time rule |
|---|---|
| `X + Y`, `X - Y` | Shape, dimension and frame must match. Two unknown frames do not establish a match. |
| `s * X`, `X / s` | A frame-free scalar scales each entry. Exponents add or subtract and the matrix keeps its frame. |
| `X @ Y` | Inner sizes match. Exponents add. Framed operands require explicit application of a typed transform. |
| `X @frame lab` | The programmer asserts a declared frame for unframed or unknown coordinates. A named frame cannot be relabeled as another. |
| `dot`, `cross`, `angle` | Pair corresponding rows with matching frames and shapes. Dot and cross add exponents. Cross retains the frame. Angle and cross require three components. |
| `norm`, `diff` | Norm returns one frame-independent magnitude per row. Diff subtracts adjacent rows and keeps the dimension and frame. |
| `sqrt`, `X^k` | Square root halves rational exponents on frame-free inputs. Integer powers scale the dimension of a scalar by the literal exponent. |

The experimental kernels use iterated `hypot` for row norms, compensated accumulation of rounded products for dot and matrix products, and independently scaled vectors for 3D angles. The numerical regression tests include cancellation and tiny and large orthogonal vectors. Finite precision still limits resolution, especially near parallel vectors. Product overflow or underflow to zero is reported at the operation where it occurs, even if a later sum could cancel an intermediate. Use standard floating-point compilation flags for this contract.

The knee example computes the unsigned included angle between two marker segments. Its transform declares lab as source and body as destination. Review project-track and numerical claims using the axioms reviewer described in `AGENTS.md`.

A unit with magnitude one reuses the operand's numeric storage. A scaled unit on a fresh read converts the buffer in place after input validation. A scaled unit on a named matrix keeps its original values available. Run `python3 research/bench_units.py /path/to/baseline/lintc build/lintc` to compare two compiler builds. The benchmark reports declared array bytes and median process wall time in milliseconds, including text input, and checks the printed row against its expected value. It measures unit handling, independently of matrix multiplication.

For matrix products with at least 128 rows and output columns and an inner size from 128 to 1024, generated C copies one right-hand column at a time into contiguous scratch space. This costs eight bytes per inner element on the tested platform. Other shapes use the existing strided kernel. Each output uses the same checked products and compensated summation order. Traversing outputs column-first can change which failing entry is encountered first.

Run the command at the top of `research/bench_matmul.c` to compare both kernels. It checks every entry against an integer reference on a repeated-cancellation workload and reports CPU time for six alternating runs. With GCC 16.2.1 at `-O2`, median strided/packed times were 36.0/33.0 ms at 255 square and 131.5/112.2 ms at 384 square. Both checked kernels matched every reference entry. Plain accumulation had maximum absolute errors of 296 and 444. The timing gain comes from memory access order, the accuracy gain from compensated summation, and the unit-buffer savings from compile-time knowledge. These timings do not establish a universal selection threshold.

### Experimental shared unit scale

Use `build/lintc --defer-product-units input.lnt -o build/product.c` to try deferred unit conversion for matrix products. In `(A * mm) @ (B * cm)`, the checker derives the original physical dimension, shape and frame. Code generation uses the raw matrices, combines the two constant unit scales once, then multiplies each output by that scale. For M×K and K×N operands this requires MN conversion multiplications instead of MK+KN when both units have nonidentity scales. The result shape determines which is cheaper. The prototype recognizes direct unit multiplications in either order and through frame annotations; a previously materialized named conversion uses the ordinary path.

The default is eager conversion. Moving a scale changes rounding and can expose or avoid an intermediate range failure. Decimal unit factors currently use binary64 approximations. Run `python3 research/compare_unit_scale.py` with Python 3.13+ after `make` to reproduce exact rational comparisons, hexadecimal output, and an FMA product-residual experiment.

For additional precision, the experimental priority is to compensate rounded products as well as sums. For finite products in a suitable exponent range, `fma(a,b,-p)` recovers the rounding residual of `p=a*b`. Exponent management and higher-precision storage are separate problems. See Ogita, Rump and Oishi, *Accurate Sum and Dot Product* (2005), and the GNU MPFR manual for multiple-precision reference arithmetic.

Additional rectangular measurements with GCC -O2 found 21–35% lower kernel CPU time on 32–96 × 384 × 512 shapes and 7–10% at 64 × 384 × 513, across ordinary dyadic and cancellation inputs. The wide-output packed path now also admits at least 32 rows, 384 inner elements and 512 output columns, with the existing 1024-element scratch bound. All packed and strided results matched the independent fixed-point reference on these inputs.


### Typed coordinate transformations

Declare endpoint names with `frame`. Bind a linear map with
`let T = transform(lab, body, R)`, then use
`let v_body = apply(lab, body, T, v_lab)`. Both endpoint names are mandatory
at both sites. Input rows must carry the declared source frame. The result
carries the explicitly requested destination and preserves its physical dimension.
Chain applications by explicitly naming both endpoints at each step.
Initial coordinate labels and matrix coefficients are supplied by the caller.
R is a dimensionless square matrix of size at least two. Lint uses row coordinates
and evaluates v_body = v_lab @ R. A transform declaration does not certify
orthogonality, invertibility, sensor calibration, or translation.

Use `rotation_quat(sensor, body, [w,x,y,z])` as a typed map in
`apply(sensor, body, q, v)`. The scalar-first Hamilton convention applies
q (0,v) conjugate(q). The constructor forms a 3×3 row-vector matrix once.
A literal row is checked at compile time. Runtime values are checked at
construction. The norm must be finite and within 32 DBL_EPSILON of one.
The constructor never silently rescales the input.

### Physical tensors for rotational mechanics

Use `tensor2(body, components)` for a homogeneous 3×3 Cartesian tensor whose
two indices refer to the declared orthonormal frame. With a quaternion rotation
from body to lab, `transform_tensor(body, lab, q, I)` changes both indices
using Rᵀ I R. The reference point is fixed. For row-vector angular velocity,
`tensor_apply(lab, I_lab, omega_lab)` computes omega_lab I_lab, carrying the
sum of the tensor and vector dimension exponents. The constructor accepts
general second-order tensors; symmetry and physical realizability of a supplied
inertia matrix are caller responsibilities. See tests/inertia.lnt.
