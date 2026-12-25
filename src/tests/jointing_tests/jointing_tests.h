#pragma once

#include "tests/suite/suite.h"
#include "tests/bodies_tests/bodies_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "sdk/lathe/lathe.h"

#define JOINTING_SCENE_HASH 0x634118633CCAB463ull

namespace tests {

	lathe::entity jointing_name ( world::entity one );

	world::entity jointing_ball ( world::world& game, double x, double y, double z );

	world::entity jointing_add ( world::world& game, world::entity on, const lathe::joint_3d& made );

	lathe::joint_3d jointing_read ( const world::world& game, world::entity one );

	void jointing_scene ( bodies_bench& bench );

	uint64_t jointing_hash ( const world::world& game );

	void jointing_ropes_hold_what_hangs_from_them ( check& report );

	void jointing_motors_turn_to_their_limits ( check& report );

	void jointing_pulls_and_poses_reach_their_targets ( check& report );

	void jointing_gears_pass_a_motor_on ( check& report );

	void jointing_breaks_under_a_load_and_mends ( check& report );

	void jointing_wakes_what_it_joins ( check& report );

	void jointing_flat_joints_turn_and_slide_in_their_plane ( check& report );

	void jointing_flat_joints_pull_rub_and_follow ( check& report );

	void jointing_scene_ends_in_fixed_bits ( check& report );

	void jointing_editor_adds_joints ( check& report );

	void jointing_outlines_show_what_is_free ( check& report );

	void jointing_tests ( suite& into );

}