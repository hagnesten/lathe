#pragma once

#include "tests/suite/suite.h"
#include "code/loader/host/host.h"
#include "jobs/pool/pool.h"
#include "stock/threading/atomic/atomic.h"
#include "sdk/lathe/lathe.h"

#define SPLITTING_TESTS_ENTITIES 6000
#define SPLITTING_TESTS_TICKS 8
#define SPLITTING_TESTS_LAMPS 2000
#define SPLITTING_TESTS_CLOSE 0.00001f

namespace tests {

	struct splitting_stage {

		bool parallel = false;
		bool alone = false;
		int32_t place = -1;
		int32_t size = -1;
		stock::atomic < int32_t > runs;
		stock::atomic < int32_t > seen;
		stock::atomic < int32_t > threads;

	};

	struct splitting_outcome {

		uint64_t hash = 0;
		int32_t entities = 0;
		int32_t runs = 0;
		int32_t seen = 0;
		int32_t blocks = 0;

	};

	extern splitting_stage splitting_now;

	void splitting_move ( lathe::context& at );

	int32_t splitting_entry ( lathe::registry* into );

	splitting_outcome splitting_play ( bool parallel, bool alone, int32_t workers );

	void splitting_gives_the_same_world_on_any_cores ( check& report );

	void splitting_shows_each_entity_once ( check& report );

	void splitting_draws_other_numbers_in_each_block ( check& report );

	void splitting_joins_commands_in_order ( check& report );

	void splitting_keeps_systems_in_order ( check& report );

	void splitting_reaches_a_running_game ( check& report );

	void splitting_refuses_what_depends_on_order ( check& report );

	void splitting_look ( lathe::context& at );

	int32_t splitting_look_entry ( lathe::registry* into );

	void splitting_casts_rays_on_any_cores ( check& report );

	void splitting_tests ( suite& into );

}