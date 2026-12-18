# Math

Lathe's math library lives in `src/stock`. It uses no system math library. Every function is built from operations IEEE 754 defines exactly (add, subtract, multiply, divide, square root, comparisons, conversions) and from whole-number operations, in a fixed order, so a result has the same bits on every machine, compiler and optimization level.

## Conventions

These hold for the whole engine.

| Subject | Decision | Why |
| --- | --- | --- |
| Handedness | Right-handed. | It is glTF's convention, so glTF import needs no conversion. |
| Axes | +X right, +Y up, -Z forward. A camera looks down -Z. | The same axes as glTF; with X right and Y up on screen, Z comes toward the viewer. |
| 2D | The same space: +X right, +Y up, in world units. Only interface space differs: origin top-left, +Y down, in pixels. | A scene holds 2D and 3D content together, so a sprite and a mesh must agree on axes. |
| Vectors and matrices | Column vectors, `M * v`, matrices stored column-major. A chain reads right to left: `projection * view * world * position`. | It is the usual written form, and the stored columns are the basis vectors and the translation. |
| Rotation | A positive angle turns counter-clockwise looking down the axis toward the origin (right-hand rule). | In 2D a positive angle turns +X toward +Y, as in mathematics, and a 2D rotation is the 3D rotation about +Z. |
| Units | Angles in radians, distances in meters, time in seconds. | The functions take radians directly, and one unit per quantity means no conversion factors in engine code. |
| Winding | Front faces are counter-clockwise. | It follows from a right-handed space with outward normals. |
| Projection | Clip-space Y up, depth from 0 to 1, reversed by default (near plane at 1, far at 0), with an infinite far plane variant. Non-reversed forms exist too. | Reversed depth spreads float precision evenly over distance. |
| Texture coordinates | (0, 0) is the top-left texel. | It matches the row order images are stored in. |
| Quaternions | Stored x, y, z, w. Euler angles are yaw (about Y), pitch (about X), roll (about Z), with roll applied first. | The layout is glTF's; the order keeps yaw about the world's up axis. |
| Colors | Linear float unless a name says sRGB. | Light adds and blends correctly only in linear values. |

## Same bits everywhere

| Rule | Detail |
| --- | --- |
| No system math | Nothing here calls a C library or a compiler math routine. Square root uses `__builtin_sqrt` and `__builtin_sqrtf`, which compile to the exact instruction. |
| No contraction, no fast-math | The build turns both off, and no function is written so that its result would depend on either. |
| Rounding mode | Round to nearest, ties to even. The engine never changes it. |
| Baseline | x86-64 with SSE2. Nothing needs a newer instruction. |
| NaN | A function that returns NaN for bad input returns `float_nan` or `double_nan` (quiet, positive, no payload). Which NaN plain arithmetic gives when both inputs are NaN is left to the hardware. |

## Scalars

`stock/math/scalar/scalar.h`. Every function exists for `float` and `double`; `abs` and `sign` also take `int32_t` and `int64_t`.

### Constants

| Name | Value |
| --- | --- |
| `pi`, `tau`, `half_pi`, `quarter_pi` | pi, 2 pi, pi / 2, pi / 4 |
| `sqrt_two`, `ln_two` | The square root of 2 and the natural logarithm of 2 |
| `degrees_per_radian`, `radians_per_degree` | 180 / pi and pi / 180 |
| `double_infinity`, `double_nan` | Positive infinity and the quiet NaN |
| `double_most`, `double_least`, `double_epsilon` | The largest finite value, the smallest normal value, and the step from 1 to the next value |

Each has a `float` twin: `pi_float`, `tau_float`, `float_infinity`, `float_most`, `float_epsilon` and so on.

### Bits and classes

| Function | Does |
| --- | --- |
| `float_bits`, `float_from_bits`, `double_bits`, `double_from_bits` | Read and build a value from its bit pattern. |
| `is_nan`, `is_finite`, `is_infinite` | Classify a value. |
| `is_negative` | True when the sign bit is set, so true for -0. |
| `abs` | Clears the sign bit; -0 becomes +0. For whole numbers the least value wraps to itself. |
| `sign` | -1, +1, or the value itself for a zero or NaN (so -0 stays -0). For whole numbers -1, 0 or 1. |
| `copy_sign ( size, sign )` | The size of the first with the sign bit of the second. |
| `sqrt` | Correctly rounded square root. |

### Rounding

| Function | Does |
| --- | --- |
| `floor`, `ceil`, `trunc` | Round down, up, or toward zero. |
| `round` | To nearest, halves away from zero. |
| `round_even` | To nearest, halves to the even neighbor. |
| `fraction` | `value - floor ( value )`, always in [0, 1). |

All are exact. A zero result keeps the sign of the input (`ceil ( -0.5 )` is -0). Infinities and NaN come back unchanged.

### Remainders

| Function | Does |
| --- | --- |
| `fmod ( value, divisor )` | `value - n * divisor` with `n` the quotient cut toward zero. The result has the sign of `value` and is smaller in size than `divisor`. |
| `remainder ( value, divisor )` | The same with `n` the nearest whole number, halves to even. The result is at most half of `divisor` in size. |
| `fmod_counted ( value, divisor, quotient )` | `fmod` that also gives the low 64 bits of the size of the quotient. |
| `wrap ( value, least, most )` | The value moved by whole ranges into [`least`, `most`). An empty or backward range gives `least`. |

`fmod` and `remainder` are exact for every input: they work on the whole-number parts of the values, so no rounding happens at all. Division by zero, an infinite `value` or a NaN give NaN. A zero result has the sign of `value`.

### Order and blending

| Function | Does |
| --- | --- |
| `min`, `max` | The smaller or larger value. When one input is NaN the other is returned. -0 orders below +0. |
| `clamp ( value, least, most )` | `min ( max ( value, least ), most )`. NaN becomes `least`. |
| `saturate` | `clamp ( value, 0, 1 )`. |
| `lerp ( from, to, amount )` | `from + ( to - from ) * amount`. Exact at 0 and for equal ends; at 1 it is within one rounding of `to`. `amount` is not clamped. |
| `inverse_lerp ( from, to, value )` | The amount that `lerp` would need to give `value`; 0 when the ends are equal. |
| `remap ( value, from_least, from_most, to_least, to_most )` | Moves a value from one range to another. |
| `step ( edge, value )` | 0 below the edge, 1 at or above it. |
| `smoothstep ( least, most, value )` | 0 to 1 over the range along `3 t^2 - 2 t^3`. An empty range is a step. |
| `radians`, `degrees` | Convert angles. |

### Neighbors and exponents

| Function | Does |
| --- | --- |
| `next_after ( from, toward )` | The next value after `from` in the direction of `toward`; `toward` itself when they are equal. |
| `split_exponent ( value, exponent )` | Splits a value into a fraction in [0.5, 1) and a power of two: `value = fraction * 2^exponent`. Zero, infinity and NaN come back unchanged with exponent 0. |
| `scale_exponent ( value, exponent )` | `value * 2^exponent`, rounded once, also when the result is subnormal. Overflow gives infinity. |

### To whole numbers

| Function | Does |
| --- | --- |
| `to_int32`, `to_int64`, `to_uint32`, `to_uint64` | Drop the fraction (toward zero). A value outside the range gives the nearest end of the range, and NaN gives 0. |
| `round_to_int32`, `floor_to_int32`, `ceil_to_int32` and the `int64` forms | Round first, then convert the same safe way. |

A plain cast from a float to a whole number is undefined when the value does not fit. These never are.

## Vectors, matrices, quaternions and transforms

These follow the conventions above: right-handed, +Y up, -Z forward, column vectors, column-major storage. They are built from the same exact operations and the engine's own `sin`, `cos`, `atan2` and `acos`, so they keep their bits too; a test hashes the results of 2,000 products, inverses, slerps, look rotations and angle readings and compares with a stored value in Debug and Release.

| Type | Header | Holds |
| --- | --- | --- |
| `vector2`, `vector3`, `vector4` | `stock/math/vectors` | `x`, `y`, `z`, `w` floats, zero by default |
| `matrix3`, `matrix4` | `stock/math/matrices` | `columns`, identity by default |
| `quaternion` | `stock/math/quaternions` | `x`, `y`, `z`, `w`, the identity rotation by default |
| `transform` | `stock/math/transforms` | `position`, `rotation`, `scale` |

### Vectors

`+`, `-`, `*` and `/` work per component and with a scalar; `widen` and `narrow` add or drop the last component. `dot`, `cross` (a scalar for `vector2`), `length`, `length_squared`, `distance`, `normalize` (a zero vector stays zero), `lerp`, `min`, `max`, `abs`, `perpendicular` and `turn` (2D, counter-clockwise for positive angles), `reflect`, `project`, `any_perpendicular` (a unit vector at a right angle, for building bases), `angle_between` (through `atan2`, accurate near 0 and pi) and `near` (each component within a tolerance).

### Matrices

`m * v` and `a * b`; `matrix_at ( m, row, column )` and `matrix_row`; `transpose`, `determinant`, `invert` (in doubles, false for a flat matrix), `invert_affine` for matrices whose last row is 0 0 0 1, `upper` and `widen` between the 3x3 and 4x4 forms, and `normal_matrix` (the inverse transpose of the upper 3x3, for normals under stretching).

| Function | Makes |
| --- | --- |
| `translation`, `scaling` | Moves and scales |
| `rotation_x`, `rotation_y`, `rotation_z` | Turns by the right-hand rule: about +Z, +X goes to +Y |
| `look_at ( eye, target, up )` | A view: the eye at the origin, the target down -Z, +X right and +Y up; looking straight along `up` still gives a valid turn |
| `perspective ( field_y, aspect, near, far )` | Reversed depth: 1 at the near plane, 0 at the far plane; clip-space +Y up |
| `perspective_infinite ( field_y, aspect, near )` | Reversed depth with no far plane: 1 at the near plane, toward 0 far away |
| `perspective_standard` | Depth 0 at the near plane and 1 at the far plane |
| `orthographic ( left, right, bottom, top, near, far )`, `orthographic_standard` | Boxes, reversed or standard depth |

`transform_point` (w = 1), `transform_vector` (w = 0) and `project_point` (divided by w) apply a matrix to a `vector3`.

### Quaternions

`a * b` turns by `b` first, then `a`. `axis_angle` and `to_axis_angle`, `rotate ( q, v )`, `conjugate`, `inverse`, `normalize`, `dot`, `length`, `slerp` (the short way, at an even pace) and `nlerp`, `rotation_between ( from, to )` (a half turn about some perpendicular axis for opposite vectors), `look_rotation ( forward, up )` (turns -Z to face `forward` with +Y toward `up`), `rotation_matrix` and `rotation`, `from_matrix` (Shepperd's method, all four branches), `angle_between` and `near` (which treats `q` and `-q` as the same rotation).

`from_euler ( yaw, pitch, roll )` turns by roll about Z first, then pitch about X, then yaw about Y: the same as `rotation_y ( yaw ) * rotation_x ( pitch ) * rotation_z ( roll )`. `to_euler` reads the angles back; looking straight up or down, where yaw and roll turn about the same axis, it keeps the yaw and gives a roll of 0.

### Transforms

A `transform` scales, then turns, then moves. `transform_matrix`, `transform_point`, `transform_vector` (scale and turn), `transform_direction` (turn only), `transform_combine ( parent, child )`, `transform_inverse`, `transform_from_matrix` (splits a matrix back into the three parts; a mirrored matrix keeps its flip as a negative x scale) and `transform_lerp` (positions and scales along straight lines, rotations by slerp). Combining and inverting are exact for uniform scales; a non-uniform scale under a rotation cannot be held by three parts, so combine such transforms as matrices.

### Tests

`space_vectors_measure_and_combine`, `space_matrices_follow_the_conventions`, `space_matrices_invert`, `space_quaternions_rotate_like_matrices`, `space_euler_angles_turn_yaw_pitch_roll`, `space_transforms_match_their_matrices`, `space_math_keeps_its_bits`.

## 64-bit positions

`stock/math/positions` has `vector2d` and `vector3d`: positions in doubles, for worlds larger than floats can hold. At 100,000 km from the origin a double still resolves a hundredth of a micrometer, where a float cannot tell a millimeter apart. The world keeps tick-side positions in these; everything near a camera or an origin works in floats through `relative ( point, origin )`, which subtracts in doubles before narrowing. `offset ( point, by )` moves a position by a float vector, `precise` and `rough` widen and narrow, and `dot`, `length`, `distance`, `normalize`, `lerp`, `cross` and `near` work as for floats.

## Fixed point

`stock::fixed` (`stock/math/fixed`) is a Q32.32 number in an `int64_t`: 32 whole bits with sign and 32 fraction bits, so steps of 2^-32 from about -2^31 to 2^31. `fixed_of` makes one from a whole number or a double (rounded to nearest, ties to even), `fixed_real` and `fixed_whole` read it back. `+` and `-` are exact; `*` and `/` round to the nearest step (the product through a 128-bit multiply, the quotient through a 128-by-64-bit long division written here, since there is no runtime division helper); `fixed_sqrt` rounds to nearest too. Everything saturates at the ends instead of wrapping, and dividing by zero gives the end with the dividend's sign. `fixed_floor`, `fixed_ceil`, `fixed_round` (halves up), `fixed_abs` and `fixed_lerp` complete it. Tests compare 20,000 random sums, products, quotients and roots with exact results.

Tests: `space_positions_stay_precise_far_away`, `fixed_point_rounds_like_exact_arithmetic`.

## Elementary functions

`sin`, `cos`, `sin_cos`, `tan`, `asin`, `acos`, `atan`, `atan2`, `exp`, `exp2`, `log`, `log2`, `log10`, `pow`, `cbrt`, `hypot`, `sinh`, `cosh` and `tanh`, each for `float` and `double`. They are written here from exact IEEE operations, like everything else in this page, so a result has the same bits in Debug and Release and on every machine.

| Group | Header | How |
| --- | --- | --- |
| `sin`, `cos`, `sin_cos`, `tan` | `stock/math/trigonometry` | Reduced to a quarter turn. Below 2^20 the multiple of pi/2 is taken off in four exact pieces; above that, the argument's bits are multiplied by 1,280 bits of 2/pi, so `sin ( 1e300 )` is as accurate as `sin ( 1 )`. The reduced angle is carried as a double-double into polynomial kernels. |
| `asin`, `acos`, `atan`, `atan2` | `stock/math/inverse_trigonometry` | `atan` from a 64-step table and a short series on the remainder, in double-double; `asin` and `acos` through `atan` of a ratio computed in double-double; `atan2` keeps the quadrant and every signed-zero case. |
| `exp`, `exp2`, `log`, `log2`, `log10`, `pow` | `stock/math/exponential` | `exp` splits off multiples of ln 2 / 128 and uses a 128-entry table of 2^(k/128) in double-double; `log` splits off the exponent and uses a table around the nearest 1/128 step. `pow` is `exp ( power * log ( base ) )` with `log` kept as a double-double, so large powers keep their accuracy. |
| `sinh`, `cosh`, `tanh` | `stock/math/hyperbolic` | From the double-double `exp` parts, with the small-argument and overflow ranges handled separately |
| `cbrt`, `hypot` | `stock/math/roots` | `cbrt` by a polynomial guess and Newton steps with an exact last correction; `hypot` scales both sides to avoid early overflow and underflow and takes a double-double square root |

The `float` forms compute the `double` result and round it once, so they are within one `float` ulp.

### Accuracy

Measured against values computed to 80 or more digits (Python's `decimal`, outside the engine) on 4,818 inputs: random values over each function's range, values next to multiples of pi/2, arguments up to the largest double, subnormals, and the overflow and underflow edges. The tests hold every function to at most one ulp; the worst errors seen are:

| Function | Worst error, ulp | Function | Worst error, ulp |
| --- | --- | --- | --- |
| `sin` | 0.508 | `cbrt` | 0.497 |
| `cos` | 0.634 | `hypot` | 0.496 |
| `tan` | 0.580 | `sinh` | 0.498 |
| `exp` | 0.499 | `cosh` | 0.497 |
| `exp2` | 0.492 | `tanh` | 0.498 |
| `log` | 0.500 | `asin` | 0.497 |
| `log2` | 0.497 | `acos` | 0.500 |
| `log10` | 0.499 | `atan` | 0.499 |
| `pow` | 0.500 | `atan2` | 0.499 |

An error under 0.5 ulp means the result was the correctly rounded value on every test input.

### Special values

Every case in C99 Annex F is followed: signed zeros pass through odd functions, `cos ( 0 )` and `exp ( 0 )` are 1, `log ( 0 )` is negative infinity and `log` of a negative value is NaN, `pow ( x, 0 )` and `pow ( 1, y )` are 1 even for NaN, `pow` of a negative base to a whole power keeps the sign, `hypot` with an infinity is infinity even beside NaN, and `atan2` gives each of the signed results for zeros and infinities. Results also come out exact where they can: `log2`, `exp2` and `pow ( 2, k )` on powers of two, `log10` and `pow ( 10, k )` on exact powers of ten, `cbrt` on cubes, `hypot` on Pythagorean triples.

### Same bits

A test hashes each function's output over 20,000 fixed inputs, `float` and `double`, and compares with stored values, so any change to a result fails the test.

### Tests

`trigonometry_is_within_one_ulp`, `exponentials_are_within_one_ulp`, `logarithms_are_within_one_ulp`, `powers_and_roots_are_within_one_ulp`, `hyperbolics_are_within_one_ulp`, `inverse_trigonometry_is_within_one_ulp`, `trigonometry_handles_special_values`, `exponentials_and_logarithms_handle_special_values`, `powers_follow_every_c99_special_case`, `roots_and_hyperbolics_handle_special_values`, `inverse_trigonometry_handles_special_values`, `atan2_follows_every_c99_special_case`, `functions_keep_their_symmetries`, `functions_agree_with_their_identities`, `exact_results_come_out_exact`, `float_functions_round_the_double_results`, `function_outputs_match_their_golden_hashes`.