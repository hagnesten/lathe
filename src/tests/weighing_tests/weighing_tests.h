#pragma once

#include "tests/suite/suite.h"
#include "ship/history/history.h"

#define WEIGHING_ROUNDS 4000

namespace tests {

	void weighing_ship ( ship::history_ship& out, int64_t made, int64_t hero, bool hat );

	void weighing_read_back_and_compare ( check& report );

	void weighing_survive_damaged_records ( check& report );

	void weighing_keep_the_newest_ships ( check& report );

	void weighing_show_what_grew ( check& report );

	void weighing_tests ( suite& into );

}