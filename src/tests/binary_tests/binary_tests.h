#pragma once

#include "tests/suite/suite.h"
#include "tests/scene_tests/scene_tests.h"
#include "world/binary/binary.h"

namespace tests {

	void binary_round_trips_a_world ( check& report );

	void binary_converts_changed_layouts ( check& report );

	int32_t binary_listed ( world::world& in, bool newer );

	void binary_converts_the_items_of_lists ( check& report );

	void binary_refuses_damaged_files ( check& report );

	void binary_tests ( suite& into );

}