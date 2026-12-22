#pragma once

#include "tests/suite/suite.h"
#include "tests/bodies_tests/bodies_tests.h"
#include "play/strands/strands.h"
#include "sdk/lathe/lathe.h"

#define ROPES_SCENE_HASH 0x6A19138929402E2Aull

namespace tests {

	world::entity ropes_add ( world::world& game, stock::vector3d at, const lathe::rope_3d& how );

	world::entity ropes_load ( world::world& game, stock::vector3d at, float mass );

	lathe::entity ropes_name ( world::entity one );

	lathe::rope_3d ropes_read ( const world::world& game, world::entity one );

	void ropes_write ( world::world& game, world::entity one, const lathe::rope_3d& how );

	void ropes_spots ( const world::world& game, world::entity one, stock::list < play::strand_spot >& out );

	void ropes_hang_straight_and_fall_asleep ( check& report );

	void ropes_sag_like_a_chain_between_two_posts ( check& report );

	void ropes_hold_heavy_loads_without_stretching ( check& report );

	void ropes_never_lift_what_swings_on_them ( check& report );

	void ropes_reel_in_and_out ( check& report );

	void ropes_drape_over_what_they_meet ( check& report );

	void ropes_come_out_of_the_wall_they_are_tied_in ( check& report );

	void ropes_snap_and_are_cut ( check& report );

	void ropes_that_bend_stiffly_stand_out ( check& report );

	void ropes_hang_in_the_plane ( check& report );

	void ropes_wake_and_let_go ( check& report );

	void ropes_give_the_same_bits_when_rebuilt ( check& report );

	void ropes_are_made_by_an_action ( check& report );

	void ropes_tests ( suite& into );

}