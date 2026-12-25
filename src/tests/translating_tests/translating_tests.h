#pragma once

#include "tests/suite/suite.h"
#include "tests/needs_tests/needs_tests.h"
#include "tests/shell_tools/shell_tools.h"
#include "workshop/project/project.h"

#define TRANSLATING_COUNTS 14

namespace tests {

	struct translating_forms {

		const char* code = "";
		const char* forms = "";

	};

	struct translating_bench {

		needs_bench files;
		journal_bench scene;
		workshop::project opened;
		workshop::action_registry registry;
		workshop::action_context at;

	};

	bool translating_make ( translating_bench& bench, check& report );

	stock::text translating_words ( const translating_bench& bench, const char* relative );

	bool translating_runs ( translating_bench& bench, const char* line, check& report );

	void translating_changes_one_line ( check& report );

	void translating_actions_undo_in_one_step ( check& report );

	void translating_says_what_is_wrong ( check& report );

	void translating_finds_gaps_and_places ( check& report );

	void plurals_follow_the_published_rules ( check& report );

	void languages_view_edits_every_language ( check& report );

	void languages_view_keeps_long_tables_quick ( check& report );

	void translating_tests ( suite& into );

}