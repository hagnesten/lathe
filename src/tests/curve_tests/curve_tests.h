#pragma once

#include "tests/suite/suite.h"
#include "tests/journal_tests/journal_tests.h"
#include "workshop/shell/shell.h"
#include "world/curves/curves.h"

namespace tests {

	void curve_passes_its_keys_smoothly ( check& report );

	void curve_is_read_by_game_code ( check& report );

	void curve_reaches_below_zero ( check& report );

	bool curve_look ( journal_bench& bench, uint64_t id, world::curve& out );

	const gui::node* curve_graph ( const workshop::shell& made );

	void curve_drag ( workshop::shell& made, float at, float level, float to_at, float to_level );

	void curve_is_edited_in_the_inspector ( check& report );

	void curve_tests ( suite& into );

}