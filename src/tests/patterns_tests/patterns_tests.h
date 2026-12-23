#pragma once

#include "tests/suite/suite.h"
#include "tests/scene_tests/scene_tests.h"
#include "world/patterns/patterns.h"

namespace tests {

	const char* patterns_crate ( int32_t version );

	float patterns_amount ( const world::world& game, const scene_test_types& types, world::entity one );

	int32_t patterns_armor ( const world::world& game, const scene_test_types& types, world::entity one );

	world::entity patterns_child ( const world::world& game, world::entity parent );

	stock::text patterns_label ( const world::world& game, const scene_test_types& types, world::entity one );

	void patterns_set_amount ( world::world& game, const scene_test_types& types, world::entity one, float amount );

	void patterns_place_trees ( check& report );

	void patterns_keep_overrides_through_changes ( check& report );

	void patterns_revert_and_apply ( check& report );

	void patterns_nest_and_vary ( check& report );

	void patterns_spawn_while_the_world_runs ( check& report );

	void patterns_tests ( suite& into );

}