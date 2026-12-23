#pragma once

#include "tests/suite/suite.h"
#include "tests/bodies_tests/bodies_tests.h"
#include "sdk/lathe/lathe.h"

#define VEHICLES_SCENE_HASH 0x82107898C0BC5BC8ull

namespace tests {

	world::entity vehicles_ground ( world::world& game, double top );

	world::entity vehicles_make ( world::world& game, const lathe::vehicle& what, double x, double y, double z, world::entity* wheels );

	void vehicles_set ( world::world& game, world::entity one, const lathe::vehicle& what );

	lathe::vehicle vehicles_state ( const world::world& game, world::entity one );

	lathe::vehicle_wheel vehicles_wheel ( const world::world& game, world::entity one );

	void vehicles_drive_and_turn_their_wheels ( check& report );

	void vehicles_sleep_and_wake_with_their_ground ( check& report );

	void vehicles_lose_and_gain_wheels ( check& report );

	void vehicles_give_the_same_bits_when_rebuilt ( check& report );

	void vehicles_are_made_by_an_action ( check& report );

	void vehicles_tests ( suite& into );

}