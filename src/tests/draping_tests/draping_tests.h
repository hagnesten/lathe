#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "tests/suite/suite.h"
#include "tests/bodies_tests/bodies_tests.h"
#include "sdk/lathe/lathe.h"

#define DRAPING_SCENE_HASH 0xFFD9FC22DCECBF4Eull

namespace tests {

	struct draping_bench {

		bodies_bench bodies;

		draping_bench ( ) = default;

		~draping_bench ( );

		draping_bench ( const draping_bench& ) = delete;

		draping_bench& operator = ( const draping_bench& ) = delete;

	};

	world::entity draping_add ( world::world& game, stock::vector3d at, const lathe::cloth_3d& how );

	world::entity draping_pin ( world::world& game, stock::vector3d at, world::entity cloth, float radius );

	void draping_move ( world::world& game, world::entity one, stock::vector3d at );

	stock::list < stock::vector3 > draping_points ( const world::world& game, world::entity one );

	double draping_height ( const world::world& game, world::entity one );

	uint64_t draping_hash ( const world::world& game );

	void draping_scene ( draping_bench& bench );

	void draping_hangs_from_what_holds_it ( check& report );

	void draping_hangs_level_when_solved_often ( check& report );

	void draping_follows_its_pins ( check& report );

	void draping_flies_in_the_wind ( check& report );

	void draping_sinks_slowly_and_is_lifted ( check& report );

	void draping_moves_whole_when_its_entity_jumps ( check& report );

	void draping_is_drawn_between_ticks ( check& report );

	void draping_tears_where_it_is_pulled_hardest ( check& report );

	void draping_torn_points_keep_their_place ( check& report );

	void draping_cuts_models ( check& report );

	void draping_gives_the_same_bits_however_it_runs ( check& report );

	void draping_shows_both_sides ( check& report );

	void draping_is_made_by_an_action ( check& report );

	void draping_tests ( suite& into );

}