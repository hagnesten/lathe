#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "tests/suite/suite.h"
#include "tests/bodies_tests/bodies_tests.h"
#include "physics/takes/takes.h"
#include "sdk/lathe/lathe.h"

#define TAKING_TEST_FILE "test.take"
#define TAKING_TEST_TICKS 90

namespace tests {

	struct taking_stage {

		bodies_bench bodies;
		world::entity group;
		world::entity wall;
		world::entity crate;
		world::entity ball;
		world::entity cloth;
		world::entity liquid;

		taking_stage ( ) = default;

		~taking_stage ( );

		taking_stage ( const taking_stage& ) = delete;

		taking_stage& operator = ( const taking_stage& ) = delete;

	};

	struct taking_shape {

		stock::vector3d crate;
		stock::vector3d ball;
		stock::list < stock::vector3 > cloth;
		stock::list < stock::vector3 > liquid;
		int32_t pieces = 0;
		stock::vector3d middle;

	};

	void taking_name ( world::world& game, world::entity one, const char* name );

	void taking_scene ( taking_stage& made, stock::vector3d at );

	void taking_record ( taking_stage& made, stock::list < taking_shape >& out );

	void taking_keep ( const physics::take& made );

	void taking_play ( taking_stage& made, const lathe::take_3d& how );

	taking_shape taking_look ( const taking_stage& of );

	double taking_gap ( const taking_shape& a, const taking_shape& b, stock::vector3d moved );

	float taking_standing ( const world::world& game, world::entity wall );

	lathe::take_3d taking_state ( const taking_stage& of );

	void taking_reads_back_what_was_written ( check& report );

	void taking_keeps_only_the_keys_it_needs ( check& report );

	void taking_plays_what_was_recorded ( check& report );

	void taking_runs_backwards_to_the_whole_wall ( check& report );

	void taking_plays_a_part_at_its_speed ( check& report );

	void taking_goes_again_and_returns ( check& report );

	void taking_lets_go_into_the_physics ( check& report );

	void taking_stands_where_its_entity_does ( check& report );

	void taking_pushes_what_is_in_its_way ( check& report );

	void taking_gives_the_same_bits_however_it_runs ( check& report );

	void taking_is_recorded_by_an_action ( check& report );

	void taking_tests ( suite& into );

}