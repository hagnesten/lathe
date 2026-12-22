#pragma once

#include "tests/suite/suite.h"

#define MIRROR_TEST_FILE "{ \"parameters\": [ { \"name\": \"side\" } ], \"layers\": [ { \"name\": \"Base\", \"start\": \"Strafe\", \"states\": [ { \"name\": \"Strafe\", \"x\": \"side\", \"points\": [ { \"clip\": \"Strafe Left\", \"x\": -1 }, { \"clip\": \"Strafe Left\", \"x\": 1, \"mirror\": true } ] }, { \"name\": \"Lean\", \"clip\": \"Aim\", \"mirror\": true } ] } ] }"

namespace tests {

	void mirrored_poses_swap_left_and_right ( check& report );

	void joints_without_a_partner_rest ( check& report );

	void mirrored_points_strafe_the_other_way ( check& report );

	void mirror_marks_are_kept_in_machine_files ( check& report );

	void mirror_tests ( suite& into );

}