#pragma once

#include "tests/suite/suite.h"
#include "world/world/world.h"

namespace tests {

	void passage_go ( world::world& game, const char* scene );

	double passage_across ( const world::world& game, uint64_t id );

	void passage_keeps_what_stays ( check& report );

	void passage_makes_nobody_twice ( check& report );

	void passage_is_the_same_every_time ( check& report );

	void passage_leaves_the_world_when_a_scene_does_not_read ( check& report );

	void passage_tests ( suite& into );

}