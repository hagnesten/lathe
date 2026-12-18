#pragma once

#include "tests/suite/suite.h"
#include "ship/player/player.h"

namespace tests {

	bool ledge_hero_at ( const world::world& in, double& x, double& y );

	void ledge_ships_runs_and_jumps ( check& report );

	void ledge_tests ( suite& into );

}