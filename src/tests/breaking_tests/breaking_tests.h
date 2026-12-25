#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "tests/suite/suite.h"
#include "tests/bodies_tests/bodies_tests.h"
#include "sdk/lathe/lathe.h"

#define BREAKING_SCENE_HASH 0xF388213A568B15EFull
#define BREAKING_TEST_PHASES 8

namespace tests {

	struct breaking_bench {

		bodies_bench bodies;

		breaking_bench ( );

		~breaking_bench ( );

		breaking_bench ( const breaking_bench& ) = delete;

		breaking_bench& operator = ( const breaking_bench& ) = delete;

	};

	struct breaking_teller {

		int32_t type = TYPES_NONE;
		bool told = false;
		lathe::hit_3d shot;

	};

	world::entity breaking_add ( world::world& game, stock::vector3d at, stock::vector3 size, const lathe::breakable_3d& how, float mass );

	world::entity breaking_ball ( world::world& game, stock::vector3d at, float mass, stock::vector3 velocity );

	stock::list < world::entity > breaking_all ( const world::world& game );

	stock::list < world::entity > breaking_ready ( const world::world& game );

	int32_t breaking_pieces ( const world::world& game, world::entity one );

	float breaking_mass ( const world::world& game );

	void breaking_wall ( breaking_bench& bench, float strength );

	void breaking_needs_a_hit_hard_enough ( check& report );

	void breaking_leaves_what_is_held ( check& report );

	void breaking_drops_what_nothing_holds ( check& report );

	void breaking_shares_out_mass_and_speed ( check& report );

	void breaking_costs_the_hitter_only_what_it_takes ( check& report );

	void breaking_goes_on_with_what_is_left ( check& report );

	void breaking_loses_pieces_while_it_lies ( check& report );

	world::entity breaking_burst ( world::world& game, stock::vector3d at, float radius, float smash );

	void breaking_wakes_what_slept_on_it ( check& report );

	void breaking_by_a_zone ( check& report );

	void breaking_shot ( world::world& game, world::entity who, stock::vector3 point, stock::vector3 impulse );

	void breaking_by_shots ( check& report );

	void breaking_tell ( world::system_context& context );

	void breaking_pass_on ( world::system_context& context );

	void breaking_hears_shots_of_every_phase ( check& report );

	void breaking_clears_its_debris ( check& report );

	void breaking_tells_the_game ( check& report );

	void breaking_draws_every_piece_once ( check& report );

	void breaking_gives_the_same_bits_however_it_runs ( check& report );

	void breaking_is_made_by_an_action ( check& report );

	void breaking_tests ( suite& into );

}