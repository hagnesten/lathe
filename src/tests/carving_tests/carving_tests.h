#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "tests/suite/suite.h"
#include "tests/bodies_tests/bodies_tests.h"
#include "sdk/lathe/lathe.h"

#define CARVING_SCENE_HASH 0xC77185CB9FD5ECA3ull

namespace tests {

	struct carving_bench {

		bodies_bench bodies;

		carving_bench ( );

		~carving_bench ( );

		carving_bench ( const carving_bench& ) = delete;

		carving_bench& operator = ( const carving_bench& ) = delete;

	};

	world::entity carving_block ( world::world& game, stock::vector3d at, lathe::vector3 size, float cell, bool moving );

	lathe::voxels_3d* carving_rule ( world::world& game, world::entity one );

	void carving_ball ( world::world& game, world::entity into, stock::vector3 at, float radius, float power );

	void carving_box ( world::world& game, world::entity into, stock::vector3 at, stock::vector3 half );

	int32_t carving_cells ( const world::world& game, world::entity one );

	stock::list < world::entity > carving_loose ( const world::world& game );

	uint64_t carving_scene_hash ( const world::world& game );

	void carving_holds_what_lies_on_it ( check& report );

	void carving_opens_a_way_through ( check& report );

	void carving_drops_what_nothing_holds ( check& report );

	void carving_splits_a_body ( check& report );

	void carving_loses_what_is_small ( check& report );

	void carving_by_shots ( check& report );

	void carving_fills ( check& report );

	void carving_clears_its_pieces ( check& report );

	void carving_tells_the_game ( check& report );

	void carving_gives_the_same_bits_however_it_runs ( check& report );

	void carving_is_made_by_actions ( check& report );

	void carving_draws_every_kind ( check& report );

	void carving_is_made_from_a_model ( check& report );

	void carving_lists_an_emptied_chunk ( check& report );

	void carving_never_gives_a_stamp_twice ( check& report );

	void carving_packs_its_kinds_for_the_card ( check& report );

	void carving_tests ( suite& into );

}