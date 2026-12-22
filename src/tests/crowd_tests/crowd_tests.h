#pragma once

#include "tests/suite/suite.h"
#include "tests/animator_tests/animator_tests.h"
#include "models/model/model.h"

#define CROWD_CHARACTERS 200
#define CROWD_LARGE 1000
#define CROWD_TICKS 200
#define CROWD_CHECKED_TICKS 20
#define CROWD_GRAIN 8
#define CROWD_BUDGET 5.0
#define CROWD_CHECKED_BUDGET 10.0
#define CROWD_LARGE_BUDGET 25.0
#define CROWD_LARGE_CHECKED_BUDGET 50.0

namespace tests {

	struct crowd_timing {

		double median = 0.0;
		double slowest = 0.0;
		double joints = 0.0;
		uint64_t hash = 0;
		bool whole = false;

	};

	extern const char* const crowd_machine;

	world::entity crowd_character ( animator_stage& stage, int32_t index );

	void crowd_joints ( const animator_stage& stage, const models::model& read, world::entity one, stock::list < stock::matrix4 >& out );

	bool crowd_run ( check& report, int32_t characters, int32_t workers, crowd_timing& out );

	void crowd_poses_characters_within_budget ( check& report );

	void crowd_tests ( suite& into );

}