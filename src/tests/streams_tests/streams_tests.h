#pragma once

#include "tests/suite/suite.h"
#include "code/loader/host/host.h"
#include "sdk/lathe/lathe.h"

namespace tests {

	struct streams_draws {

		uint32_t own = 0;
		uint32_t each [ 2 ] = { };

		bool operator == ( const streams_draws& other ) const = default;

	};

	struct streams_stage {

		lathe::entity who [ 2 ];
		streams_draws left;
		streams_draws right;

	};

	extern streams_stage streams_now;

	void streams_take ( lathe::context& at, streams_draws& into );

	void streams_left ( lathe::context& at );

	void streams_right ( lathe::context& at );

	int32_t streams_entry ( lathe::registry* into );

	streams_stage streams_run ( int64_t tick, uint64_t seed, int32_t before, uint32_t shared, jobs::pool* on );

	void systems_draw_from_streams_of_their_own ( check& report );

	void random_streams_come_back_with_the_tick ( check& report );

	void networked_entities_draw_alike_on_every_machine ( check& report );

	void game_code_draws_the_engine_numbers ( check& report );

	void streams_tests ( suite& into );

}