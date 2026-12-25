#pragma once

#include "tests/suite/suite.h"
#include "world/world/world.h"
#include "sdk/lathe/lathe.h"

#define TILEWALKING_TESTS_STEP ( 1.0f / 60.0f )
#define TILEWALKING_TESTS_TICKS 1200

namespace tests {

	world::entity tilewalking_map ( world::world& game, const char* drawn, int32_t width, int32_t height, uint32_t grid, bool solid );

	world::entity tilewalking_agent ( world::world& game, double x, double y, float to_x, float to_y );

	lathe::nav_agent_2d tilewalking_read ( const world::world& game, world::entity one );

	void tilewalking_send ( world::world& game, world::entity one, float x, float y );

	int32_t tilewalking_run ( world::world& game, world::entity one, world::entity map, bool& clear );

	void tilewalking_layout_matches_the_sdk ( check& report );

	void tilewalking_goes_around_walls ( check& report );

	void tilewalking_never_cuts_a_corner ( check& report );

	void tilewalking_walks_every_grid ( check& report );

	void tilewalking_follows_a_map_that_changes ( check& report );

	void tilewalking_stops_near_what_it_cannot_reach ( check& report );

	void tilewalking_finds_the_shortest_way ( check& report );

	void tilewalking_tests ( suite& into );

}