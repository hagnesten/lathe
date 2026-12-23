#pragma once

#include "tests/suite/suite.h"
#include "tests/journal_tests/journal_tests.h"
#include "workshop/actions/actions.h"

namespace tests {

	struct patterning_bench {

		journal_bench level;
		workshop::action_registry registry;
		workshop::action_context at;
		workshop::project opened;
		stock::text root;
		uint64_t top = 0;
		uint64_t lid = 0;

	};

	bool patterning_start ( patterning_bench& bench );

	void patterning_end ( patterning_bench& bench );

	workshop::action_result patterning_do ( patterning_bench& bench, const char* action, uint64_t id, const char* rest );

	bool patterning_says ( const patterning_bench& bench, uint64_t id, const char* fact );

	void patterning_makes_places_and_undoes ( check& report );

	void patterning_applies_and_reverts_changes ( check& report );

	void patterning_variants_follow_their_base ( check& report );

	void patterning_survives_renames_and_refuses_mistakes ( check& report );

	void patterning_shows_and_reverts_in_the_inspector ( check& report );

	void patterning_catches_up_with_changed_files ( check& report );

	void patterning_reaches_the_playing_game ( check& report );

	void patterning_tests ( suite& into );

}