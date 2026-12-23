#pragma once

#include "tests/suite/suite.h"
#include "world/world/world.h"

namespace tests {

	int32_t switching_seen ( world::world& in, int32_t type );

	void switching_rests_whole_trees ( check& report );

	void switching_queries_skip_what_rests ( check& report );

	void switching_is_kept_in_scenes ( check& report );

	void switching_stops_bodies_until_turned_on ( check& report );

	void switching_takes_tile_maps_out_of_the_way ( check& report );

	void switching_works_from_the_editor ( check& report );

	void switching_reaches_clients ( check& report );

	void attaching_keeps_things_in_place ( check& report );

	void attaching_works_through_commands ( check& report );

	void switching_tests ( suite& into );

}