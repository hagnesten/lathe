#pragma once

#include "tests/suite/suite.h"
#include "tests/scene_tests/scene_tests.h"
#include "world/scenes/scenes.h"

namespace tests {

	uint32_t scenes_test_build ( world::world& game, world::scene_set& set, scene_test_types& types );

	stock::text scenes_test_text ( const world::world& game, uint32_t scene );

	bool scenes_test_ascending ( const stock::text& text );

	stock::text scenes_test_without ( const stock::text& text, uint64_t id );

	void scenes_keep_ids_through_saves ( check& report );

	void scenes_change_only_the_lines_that_changed ( check& report );

	void scenes_load_several_at_once ( check& report );

	void scenes_tests ( suite& into );

}