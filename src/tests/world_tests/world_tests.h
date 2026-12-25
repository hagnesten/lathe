#pragma once

#include "tests/suite/suite.h"
#include "world/world/world.h"
#include "world/queries/queries.h"
#include "world/commands/commands.h"
#include "world/resources/resources.h"
#include "world/events/events.h"

namespace tests {

	struct world_test_types {

		int32_t health = TYPES_NONE;
		int32_t spot = TYPES_NONE;
		int32_t turn = TYPES_NONE;
		int32_t player = TYPES_NONE;
		int32_t clock = TYPES_NONE;
		int32_t bump = TYPES_NONE;

	};

	world_test_types world_test_register ( world::world& into );

	void world_types_describe_their_layout ( check& report );

	void world_types_refuse_bad_records ( check& report );

	void world_entities_reuse_ids_last_freed_first ( check& report );

	void world_rows_stay_packed_in_chunks ( check& report );

	void world_components_move_between_tables ( check& report );

	void world_writes_mark_their_chunks ( check& report );

	void world_queries_match_and_walk_chunks ( check& report );

	void world_queries_find_one_entity ( check& report );

	void world_queries_skip_unchanged_chunks ( check& report );

	void world_commands_apply_in_a_fixed_order ( check& report );

	void world_resources_and_events ( check& report );

	int32_t world_test_turn ( world::world& in, int32_t type, int64_t tick );

	void events_wait_for_their_tick ( check& report );

	void events_that_wait_can_be_dropped ( check& report );

	void events_that_wait_rewind_with_the_world ( check& report );

	void world_tests ( suite& into );

}