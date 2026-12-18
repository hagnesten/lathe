#pragma once

#include "tests/suite/suite.h"

#define MATH_SCALAR_TRUNC 0
#define MATH_SCALAR_FLOOR 1
#define MATH_SCALAR_CEIL 2
#define MATH_SCALAR_ROUND 3
#define MATH_SCALAR_EVEN 4

namespace tests {

	int64_t math_rounded_parts ( uint64_t part, int32_t exponent, bool negative, int32_t mode );

	uint64_t math_shift_rest ( uint64_t value, int32_t shift, uint64_t divisor, uint64_t& parity );

	void scalar_signs_and_classes_read_the_bits ( check& report );

	void scalar_rounding_matches_whole_number_arithmetic ( check& report );

	void scalar_rounding_handles_halves_zeros_and_huge_values ( check& report );

	void scalar_min_max_and_clamp_order_zeros_and_skip_nan ( check& report );

	void scalar_lerp_remap_and_steps ( check& report );

	void scalar_fmod_is_exact ( check& report );

	void scalar_remainder_rounds_the_quotient_to_even ( check& report );

	void scalar_wrap_stays_inside_the_range ( check& report );

	void scalar_next_after_steps_one_value ( check& report );

	void scalar_split_and_scale_exponent_round_once ( check& report );

	void scalar_integer_conversions_saturate ( check& report );

	void math_scalar_tests ( suite& into );

}