#pragma once

#include "tests/suite/suite.h"
#include "world/schedule/schedule.h"
#include "world/queries/queries.h"

#define SCHEDULE_TEST_SYSTEMS 12
#define SCHEDULE_TEST_ROWS 3000

namespace tests {

	struct schedule_probe {

		world::query everything;
		int32_t seen = 0;
		int32_t events = 0;
		int32_t health = TYPES_NONE;
		int32_t bump = TYPES_NONE;

	};

	struct schedule_mixer {

		world::query rows;
		int32_t writes = TYPES_NONE;
		int32_t reads = TYPES_NONE;
		float salt = 0.0f;
		world::entity poke;

	};

	void schedule_nothing ( world::system_context& context );

	void schedule_spawn ( world::system_context& context );

	void schedule_count ( world::system_context& context );

	void schedule_mix ( world::system_context& context );

	world::system_record schedule_test_system ( const char* name, world::phase when, int32_t module, world::system_run run, void* given );

	uint64_t schedule_test_hash ( world::world& in );

	void schedule_orders_by_constraints_then_module_then_declaration ( check& report );

	void schedule_refuses_bad_constraints ( check& report );

	void schedule_applies_commands_between_phases ( check& report );

	void schedule_says_what_each_system_waits_for ( check& report );

	void schedule_on_jobs_matches_one_by_one ( check& report );

	void schedule_tests ( suite& into );

}