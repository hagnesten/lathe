#pragma once

#include "tests/suite/suite.h"
#include "stock/numbers/random/random.h"
#include "stock/math/transforms/transforms.h"
#include "stock/math/positions/positions.h"
#include "stock/math/fixed/fixed.h"
#include "stock/math/wide/wide.h"

#define MATH_SPACE_HASH 0x89986FFC9A240B44ull

namespace tests {

	stock::vector3 space_random_vector ( stock::random_state& random, float size );

	stock::quaternion space_random_rotation ( stock::random_state& random );

	void space_vectors_measure_and_combine ( check& report );

	void space_matrices_follow_the_conventions ( check& report );

	void space_matrices_invert ( check& report );

	void space_quaternions_rotate_like_matrices ( check& report );

	void space_euler_angles_turn_yaw_pitch_roll ( check& report );

	void space_transforms_match_their_matrices ( check& report );

	void space_math_keeps_its_bits ( check& report );

	void space_positions_stay_precise_far_away ( check& report );

	void wide_math_matches_one_at_a_time ( check& report );

	void fixed_point_rounds_like_exact_arithmetic ( check& report );

	void math_space_tests ( suite& into );

}