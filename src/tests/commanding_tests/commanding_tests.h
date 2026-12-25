#pragma once

#include "code/loader/load/load.h"
#include "play/typing/typing.h"
#include "ship/prompting/prompting.h"
#include "tests/suite/suite.h"

namespace tests {

	struct commanding_bench {

		code::loaded_module held;
		play::play_state game;
		stock::text root;

	};

	const char* commanding_header ( );

	const char* commanding_code ( );

	bool commanding_start ( check& report, const char* name, commanding_bench& out );

	bool commanding_module ( check& report, const char* name, commanding_bench& out );

	void commanding_stop ( commanding_bench& of );

	bool commanding_says ( check& report, commanding_bench& of, const char* line, bool fine, const char* words );

	int32_t commanding_crates ( const commanding_bench& of );

	void typed_lines_split_into_words ( check& report );

	void typed_settings_are_read_and_set ( check& report );

	void typed_commands_reach_the_next_tick ( check& report );

	void typed_lines_happen_again_after_going_back ( check& report );

	void typed_stands_only_where_it_can ( check& report );

	void console_types_into_the_game ( check& report );

	bool commanding_press ( commanding_bench& of, ship::prompting_state& prompt, os::key pressed );

	void console_opens_over_a_shipped_game ( check& report );

	void console_lines_start_a_game ( check& report );

	void commanding_tests ( suite& into );

}