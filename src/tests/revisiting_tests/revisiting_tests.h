#pragma once

#include "tests/suite/suite.h"
#include "tests/shell_tools/shell_tools.h"
#include "workshop/versioning/versioning.h"

namespace tests {

	bool revisiting_repository ( check& report, workshop::changes_state& git, stock::text& root );

	void revisiting_keep ( check& report, workshop::changes_state& git, const char* message );

	void revisiting_reads_a_list_of_commits ( check& report );

	void revisiting_compares_and_restores_a_commit ( check& report );

	void revisiting_compares_a_pattern_on_disk ( check& report );

	void revisiting_shows_commits_in_the_states_view ( check& report );

	void revisiting_tests ( suite& into );

}