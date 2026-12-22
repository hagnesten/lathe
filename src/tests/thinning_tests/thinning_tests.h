#pragma once

#include "tests/suite/suite.h"
#include "models/model/model.h"

#define THINNING_TESTS_RINGS 32
#define THINNING_TESTS_DAMAGE 400

namespace tests {

	void thinning_ball ( models::model& out );

	void thinning_sheet ( models::model& out, int32_t side, bool split );

	bool thinning_whole ( const models::model& made );

	void thinning_keeps_a_ball_round ( check& report );

	void thinning_keeps_edges_and_parts ( check& report );

	void thinning_keeps_what_moves ( check& report );

	void thinning_survives_strange_meshes ( check& report );

	void joining_makes_one_of_what_looks_the_same ( check& report );

	void thinning_tests ( suite& into );

}