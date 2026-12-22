#pragma once

#include "tests/suite/suite.h"
#include "tests/journal_tests/journal_tests.h"
#include "sdk/lathe/lathe.h"

namespace tests {

	lathe::outline_2d contouring_now ( const journal_bench& bench, uint64_t id );

	void contouring_edits_points_by_action ( check& report );

	void contouring_traces_a_sprite ( check& report );

	void contouring_points_are_dragged_in_the_scene ( check& report );

	void contouring_tests ( suite& into );

}