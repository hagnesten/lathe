#pragma once

#include "tests/suite/suite.h"
#include "tests/scene_tests/scene_tests.h"
#include "world/binary/binary.h"

namespace tests {

	void binary_round_trips_a_world ( check& report );

	void binary_converts_changed_layouts ( check& report );

	void binary_refuses_damaged_files ( check& report );

	void binary_tests ( suite& into );

}