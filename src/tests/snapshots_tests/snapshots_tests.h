#pragma once

#include "tests/suite/suite.h"
#include "tests/world_tests/world_tests.h"
#include "world/snapshots/snapshots.h"
#include "world/schedule/schedule.h"

namespace tests {

	struct snapshots_stepper {

		world::query rows;
		int32_t health = TYPES_NONE;
		int32_t spot = TYPES_NONE;
		int32_t ticks = 0;

	};

	void snapshots_build ( world::world& game, world_test_types& types, stock::list < world::entity >& made );

	void snapshots_step ( world::system_context& context );

	void snapshots_restore_the_world_exactly ( check& report );

	void snapshots_hash_only_tick_data ( check& report );

	void snapshots_hash_only_the_fields_of_events ( check& report );

	void snapshots_compare_finds_changed_rows ( check& report );

	void snapshots_rewind_and_replay ( check& report );

	void snapshots_tests ( suite& into );

}