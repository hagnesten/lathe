#pragma once

#include "tests/suite/suite.h"
#include "physics/dynamics/space/space.h"

#define JOINT_FIRM_MOTOR 1.0e6f
#define JOINT_EXACT_HASH 0x000776593AC11007ull
#define JOINT_SCENE_HASH 0xA8F19D3662E72945ull

namespace tests {

	struct joint_bench {

		physics::space world;
		int32_t post = -1;

	};

	void joint_start ( joint_bench& bench, stock::vector3 gravity );

	int32_t joint_ball ( joint_bench& bench, float x, float y, float z );

	physics::joint_definition joint_between ( physics::joint_kind kind, int32_t a, int32_t b, stock::vector3 anchor );

	float joint_turn_z ( const joint_bench& bench, int32_t body );

	void joint_scene ( joint_bench& bench );

	void joint_cones_stop_a_swing_at_each_width ( check& report );

	void joint_cones_stop_a_twist_at_its_limit ( check& report );

	void joint_poses_are_reached_and_held ( check& report );

	void joint_poses_push_no_harder_than_their_most ( check& report );

	void joint_pulls_carry_a_body_to_its_target ( check& report );

	void joint_wheels_ride_on_their_springs ( check& report );

	void joint_axes_hold_slide_and_stop_one_by_one ( check& report );

	void joint_gears_keep_their_ratio ( check& report );

	void joint_racks_move_by_their_teeth ( check& report );

	void joint_cranks_moved_by_hand_drive_a_gear ( check& report );

	void joint_gears_leave_with_the_hinge_they_ride ( check& report );

	void joint_breaks_past_its_strength ( check& report );

	void joint_memory_saves_and_resumes_the_same_step ( check& report );

	int32_t joint_arm ( joint_bench& bench, physics::joint_kind kind, bool exact, float load );

	void joint_exact_arms_do_not_sag ( check& report );

	void joint_exact_rings_and_branches_hold ( check& report );

	void joint_exact_rods_bend_as_a_beam_does ( check& report );

	int32_t joint_bar ( joint_bench& bench, int32_t before, float x, const physics::joint_drive& drive );

	void joint_drives_turn_as_their_springs_say ( check& report );

	void joint_drives_carry_what_hangs_on_them ( check& report );

	void joint_settled_chains_never_come_apart ( check& report );

	void joint_exact_scene_ends_in_fixed_bits ( check& report );

	void joint_tests ( suite& into );

}