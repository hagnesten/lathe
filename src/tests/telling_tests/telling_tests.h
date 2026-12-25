#pragma once

#include "tests/suite/suite.h"
#include "play/telling/telling.h"
#include "world/schedule/schedule.h"

namespace tests {

	void telling_say ( play::telling_state& into, const world::system_context& from, const char* system, int32_t block, const char* words, const lathe::report_value* given, int32_t count );

	void telling_count_aloud ( world::system_context& context );

	void telling_fills_in_its_values ( check& report );

	void telling_reads_the_same_whatever_ran_first ( check& report );

	void telling_tells_each_tick_once ( check& report );

	void telling_leaves_out_what_runs_ahead ( check& report );

	void telling_lets_go_of_the_oldest_lines ( check& report );

	void telling_writes_lines_and_records ( check& report );

	void telling_gathers_checks_of_a_tick ( check& report );

	bool telling_file_holds ( const stock::text& path, const stock::text& words );

	void checks_in_game_code_name_their_place ( check& report );

	void telling_tests ( suite& into );

}