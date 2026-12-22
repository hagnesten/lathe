#pragma once

#include "tests/suite/suite.h"
#include "world/world/world.h"

#define HANDLES_HERO "da338c6702f824be7394661de440497e"
#define HANDLES_COIN "0123456789abcdef0011223344556677"

namespace tests {

	int32_t handles_type ( world::world& in );

	uint64_t handles_key ( const world::world& in, world::entity one, int32_t type );

	bool handles_moved ( const void* given, const stock::text& value, stock::text& id, stock::text& now );

	void handles_come_from_the_file_id ( check& report );

	void handles_are_written_as_paths_and_follow_their_file ( check& report );

	void handles_reach_game_code ( check& report );

	void handles_tests ( suite& into );

}