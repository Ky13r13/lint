# Movement vectors in Lint

Start with one question the C runtime can answer end to end. Given two timestamped positions in the same Cartesian frame, what was the average velocity, and how large was it? This exercises dimensional subtraction, division by time, and a vector norm before committing the language to syntax or a dataset format.

## What the repository supports today

In /home/glsu6/Documents/lint, src/quantity.h defines a scalar double paired with seven int64_t SI dimension exponents. The seven entries describe a physical dimension. Spatial x, y, and z are three measurements that share one such dimension. src/quantity.c implements construction, dimension equality, and checked scalar addition. src/main.c checks that failed addition preserves the destination. The design log identifies subtraction and multiplication as the next operations. The inspected tree contains no movement samples, vector type, or parser. The paths below assume positions can be obtained in a common frame and normalized to metres at input.

## Implementation paths

| Path | First deliverable | What it establishes | Main tradeoff |
|---|---|---|---|
| A. Extend the C runtime | Two positions and timestamps produce average velocity and its norm | Operator semantics, dimensions, frame checks, numerical errors | Exercises one interval at a time |
| B. Add a sampled trajectory | An array of positions and timestamps produces velocity at each interior sample | Accuracy under uneven sampling, noise and gaps | Requires an explicit estimator and endpoint policy |
| C. Expose the operations in the language | An expression such as `norm((p1 - p0) / dt)` evaluates through the tested runtime | Shape and dimension diagnostics usable by a programmer | Parser and type-checker work adds little evidence about estimator accuracy |

Implement A first, then evaluate B on a known trajectory. Once those interfaces hold up, C can use the same operator rules. If the actual input is IMU telemetry, begin with a body-frame angular-rate or specific-force vector and its norm. Recovering a world-frame trajectory introduces attitude, gravity convention, bias, and initial conditions as separate inputs.

## First C milestone

1. Extend the scalar primitives with subtraction and division. Subtraction requires equal dimensions. Division subtracts dimension exponents and rejects a zero denominator. Check exponent range before signed integer arithmetic. Use the existing status and output-pointer convention and commit the result only after all checks succeed.
2. Represent a Cartesian vector with three doubles sharing one Dimension. Associate positions with a named frame and origin. For the first operation, require matching frame identifiers, canonical units, finite components, and increasing finite timestamps. A position difference produces a displacement in that frame. Dividing displacement by elapsed time produces velocity with LENGTH = 1 and TIME = -1.
3. Compute the norm with nested C17 hypot calls, returning a Quantity with the vector's original dimension. This avoids explicitly squaring potentially large components and needs no fractional dimension exponents. At trajectory scale, store the dimension, unit convention, and frame once per homogeneous series. Keep timestamps and samples aligned by index.

**Hand-checkable fixture.** At times 10 and 12 s, take positions (1, 2, 3) and (7, 10, 3) m. The displacement is (6, 8, 0) m, average velocity is (3, 4, 0) m/s, and its norm is 5 m/s. For a curved path this last quantity is the magnitude of average velocity. Average speed requires distance traveled over the interval. A return to the starting point is a useful test of the distinction.

## Timestamped movement and numerical accuracy

For three positions around sample i, let h₋ and h₊ be the preceding and following time intervals. Compute interval velocities u₋ and u₊. The derivative of the quadratic through the samples at the middle timestamp is

    vᵢ = [h₊/(h₋ + h₊)] u₋ + [h₋/(h₋ + h₊)] u₊.

This recovers the derivative of a quadratic on an uneven time grid. For x = t² sampled at 0, 1, and 3 s, the interval slopes are 1 and 4 m/s and the weighted result is 2 m/s. The endpoint-to-endpoint slope gives 3 m/s, which would misstate velocity at t = 1 s. Start with interior samples only. Mark gaps using a threshold specified for the acquisition system. If timestamps arrive as integer ticks, difference them in a checked range before converting elapsed time to seconds. NumPy supplies an independent comparison via `numpy.gradient(position, time, axis=0)` on arrays shaped (samples, 3). [NumPy gradient](https://numpy.org/doc/stable/reference/generated/numpy.gradient.html)

For noisy data on a regular grid, compare finite differences with a local polynomial derivative. Use the actual sampling interval, and fit along the time axis. Record window duration, polynomial degree, peak-speed error, and componentwise velocity RMSE against a known trajectory. A wider window can smooth away a short movement. For irregular sampling, fit against actual time offsets or document a resampling step before using fixed-spacing coefficients. [SciPy Savitzky–Golay filter](https://docs.scipy.org/doc/scipy/reference/generated/scipy.signal.savgol_filter.html)

| Validation case | Acceptance criterion |
|---|---|
| Stationary point and constant velocity | Zero velocity for the stationary case. Constant velocity recovered within a stated floating-point tolerance at every valid interval |
| Circular path of radius R and angular rate ω | Interior velocity approaches the analytic tangent under grid refinement and speed approaches R·abs(ω) |
| Same trajectory under a rigid rotation | Velocity rotates with the coordinates and its norm agrees within tolerance |
| Repeated timestamp, frame mismatch, or nonfinite component | Explicit failure and preserved output |
| Components (3e200, 4e200, 0) | Finite norm near 5e200 despite overflow in naive component squaring |

The first decision that needs real movement data is the estimator window and gap policy. A short recording with timestamps, axis conventions, units, and one known maneuver would let those choices be measured against the motion of interest.
