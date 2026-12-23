#pragma once

#include "tests/suite/suite.h"
#include "tests/journal_tests/journal_tests.h"
#include "workshop/shell/shell.h"
#include "gui/widgets/field/field.h"

namespace tests {

	struct fields_bench {

		stock::text root;
		workshop::project game;
		journal_bench scene;
		workshop::action_registry registry;
		workshop::action_context at;
		workshop::shell made;
		stock::list < uint8_t > bytes;
		fonts::face font;
		uint64_t one = 0;

		~fields_bench ( );

	};

	bool fields_start ( fields_bench& bench, check& report );

	void fields_show ( fields_bench& bench, const char* line );

	bool fields_type ( fields_bench& bench, const char* hint, const char* words, gui::field_end how );

	void fields_console_runs_only_on_enter ( check& report );

	void fields_that_create_act_only_on_enter ( check& report );

	void fields_of_settings_keep_what_was_typed ( check& report );

	bool fields_shows_words ( const fields_bench& bench, const char* words );

	void fields_settings_say_when_systems_run ( check& report );

	void fields_tests ( suite& into );

}