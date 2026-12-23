#pragma once

#include "tests/suite/suite.h"
#include "os/threading/threads/threads.h"
#include "program/hailing/hailing.h"
#include "stock/threading/atomic/atomic.h"
#include "tests/shell_tools/shell_tools.h"

#define HAILING_TESTS_PATIENCE 20000000000ll
#define HAILING_TESTS_PAUSE 1000000ll

namespace tests {

	struct hail_bench {

		stock::text folder;
		shell_bench shell;
		program::hail_door door;
		stock::list < program::hail_editor > open;
		int32_t ran = 0;

		~hail_bench ( );

	};

	struct hail_asking {

		program::hail_editor editor;
		stock::text line;
		workshop::action_result said;
		bool reached = false;
		stock::atomic < int32_t > done;

	};

	bool hail_bench_start ( hail_bench& bench, check& report );

	workshop::action_result hail_bench_answer ( void* given, const stock::text& line );

	void hail_bench_work ( void* given );

	bool hail_bench_ask ( hail_bench& bench, hail_asking& asking );

	void hailing_runs_an_action_in_the_open_editor ( check& report );

	void hailing_turns_away_who_lacks_the_key ( check& report );

	void hailing_lists_editors_while_they_are_open ( check& report );

	void hailing_picks_the_editor_of_a_project ( check& report );

	void hailing_tests ( suite& into );

}