#pragma once

#include "tests/suite/suite.h"
#include "world/world/world.h"
#include "sdk/lathe/lathe.h"

namespace tests {

	world::entity quality_scene ( world::world& game, uint32_t level );

	void quality_levels_take_away ( check& report );

	void quality_own_follows_its_fields ( check& report );

	void quality_readies_every_level ( check& report );

	void quality_tests ( suite& into );

}