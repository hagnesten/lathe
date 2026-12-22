#pragma once

#include "tests/suite/suite.h"
#include "tests/figures_tests/figures_tests.h"

namespace tests {

	void borrowing_donor ( const figures_bench& made );

	stock::text borrowing_line ( const figures_bench& made, const char* action, const char* rest );

	bool borrowing_file_there ( const figures_bench& made );

	void borrowed_clips_play_and_undo ( check& report );

	void body_parts_set_by_hand_are_kept_and_undone ( check& report );

	void bodies_edited_outside_are_read_again ( check& report );

	void borrowing_tests ( suite& into );

}