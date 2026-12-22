#pragma once

#include "tests/suite/suite.h"
#include "tests/bodies_tests/bodies_tests.h"
#include "sdk/lathe/lathe.h"

#define SURFACES_SCENE_HASH 0xF5CDD441A0E04286ull

namespace tests {

	world::entity surfaces_slab ( world::world& game, double x, double y, double z, float width, float height, float depth );

	world::entity surfaces_slab_flat ( world::world& game, double x, double y, float width, float height );

	void surfaces_give ( world::world& game, world::entity one, int32_t type, const void* what, int32_t size );

	void surfaces_throw ( world::world& game, world::entity one, stock::vector3 velocity );

	stock::vector3 surfaces_speed ( const world::world& game, world::entity one );

	void surfaces_carry_what_lies_on_them ( check& report );

	void surfaces_wake_and_stop_what_they_carry ( check& report );

	void surfaces_turn_what_lies_on_them ( check& report );

	void surfaces_of_parts_run_by_themselves ( check& report );

	void surfaces_let_bodies_up_and_hold_them ( check& report );

	void surfaces_hold_fast_bodies ( check& report );

	void surfaces_work_in_the_plane_and_on_tiles ( check& report );

	void surfaces_carry_and_drop_walkers ( check& report );

	void surfaces_give_the_same_bits_when_rebuilt ( check& report );

	void surfaces_are_made_by_an_action ( check& report );

	void surfaces_tests ( suite& into );

}