#pragma once

#include "tests/suite/suite.h"
#include "tests/bodies_tests/bodies_tests.h"
#include "tests/solver_tests/solver_tests.h"
#include "sdk/lathe/lathe.h"

#define ZONES_SCENE_HASH 0xBC465409F1F384FAull

namespace tests {

	world::entity zones_make ( world::world& game, const lathe::force_zone_3d& what, double x, double y, double z, float width, float height, float depth );

	world::entity zones_make_flat ( world::world& game, const lathe::force_zone_2d& what, double x, double y, float width, float height );

	void zones_mass ( world::world& game, world::entity one, float mass );

	bool zones_asleep ( const world::world& game, world::entity one );

	void zones_measure_what_is_under_water ( check& report );

	void zones_measure_areas_in_the_plane ( check& report );

	void zones_float_bodies_at_their_waterline ( check& report );

	void zones_push_by_mass_or_by_force ( check& report );

	void zones_draw_and_fade ( check& report );

	void zones_carry_bodies_with_their_flow ( check& report );

	void zones_wake_what_sleeps_in_them ( check& report );

	void zones_act_in_the_plane ( check& report );

	void zones_give_the_same_bits_when_rebuilt ( check& report );

	void zones_are_made_by_an_action ( check& report );

	void zones_tests ( suite& into );

}