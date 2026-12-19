#pragma once

#include "tests/suite/suite.h"
#include "tests/animator_tests/animator_tests.h"

#define CROWD_CHARACTERS 200
#define CROWD_TICKS 30
#define CROWD_BUDGET 5.0
#define CROWD_CHECKED_BUDGET 10.0

namespace tests {

	extern const char* const crowd_machine;

	world::entity crowd_character ( animator_stage& stage, int32_t index );

	void crowd_poses_200_characters_within_budget ( check& report );

	void crowd_tests ( suite& into );

}