#pragma once

#include "tests/suite/suite.h"
#include "code/errands/errands.h"
#include "tests/journal_tests/journal_tests.h"
#include "workshop/errands/errands.h"

namespace tests {

	struct errands_bench {

		journal_bench made;
		workshop::action_registry registry;
		workshop::action_context at;
		int32_t owner = 0;
		int32_t newer = 0;

	};

	void errands_plant ( lathe::desk& at, const lathe::errand_value* given );

	void errands_again ( lathe::desk& at, const lathe::errand_value* given );

	void errands_open ( lathe::desk& at, const lathe::errand_value* given );

	void errands_ring ( lathe::desk& at, const lathe::errand_value* given );

	bool errands_never ( void* given, const char* path, stock::text& why );

	void errands_offer ( const char* name, const char* title, void ( *run ) ( lathe::desk&, const lathe::errand_value* ), const void* owner );

	void errands_start ( errands_bench& bench );

	const char* errands_code ( );

	void game_actions_are_read_from_code ( check& report );

	void game_actions_are_one_step ( check& report );

	void game_actions_keep_their_answers_and_selection ( check& report );

	void game_actions_follow_the_code ( check& report );

	void game_actions_quote_what_they_are_given ( check& report );

	void game_actions_run_from_a_built_module ( check& report );

	void errands_tests ( suite& into );

}