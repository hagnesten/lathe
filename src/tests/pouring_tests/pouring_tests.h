#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "tests/suite/suite.h"
#include "tests/draping_tests/draping_tests.h"
#include "sdk/lathe/lathe.h"

#define POURING_SCENE_HASH 0x38BBF87C6D65D3FCull

namespace tests {

	world::entity pouring_add ( world::world& game, stock::vector3d at, const lathe::liquid_3d& how );

	world::entity pouring_spout ( world::world& game, stock::vector3d at, world::entity liquid, float flow );

	world::entity pouring_meter ( world::world& game, stock::vector3d at, lathe::vector3 size );

	float pouring_liters ( const world::world& game, world::entity meter );

	void pouring_tank ( world::world& game, double x, float half );

	int32_t pouring_count ( const world::world& game, world::entity liquid );

	void pouring_fills_its_box ( check& report );

	void pouring_runs_from_a_spout ( check& report );

	void pouring_keeps_a_stream_together ( check& report );

	void pouring_drains_and_dries ( check& report );

	void pouring_lifts_bodies_and_sleeps ( check& report );

	void pouring_gives_the_same_bits_however_it_runs ( check& report );

	void pouring_is_drawn_and_outlined ( check& report );

	void pouring_is_made_by_an_action ( check& report );

	void pouring_tests ( suite& into );

}