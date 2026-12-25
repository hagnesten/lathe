#pragma once

#include "tests/suite/suite.h"
#include "world/world/world.h"

namespace tests {

	void beside_bench ( world::world& game );

	void beside_ask ( world::world& game, const char* scene, int32_t pace );

	void beside_drop ( world::world& game, const char* scene );

	int32_t beside_seen ( world::world& game );

	void beside_scenes_come_whole ( check& report );

	void beside_scenes_go_alone ( check& report );

	void beside_loading_survives_rewinding ( check& report );

	void beside_mistakes_change_nothing ( check& report );

	void beside_clients_follow ( check& report );

	void beside_game_code_opens_and_drops ( check& report );

	void beside_scenes_show_in_the_hierarchy ( check& report );

	void beside_tests ( suite& into );

}