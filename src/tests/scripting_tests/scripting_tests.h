#pragma once

#include "tests/suite/suite.h"
#include "tests/journal_tests/journal_tests.h"
#include "workshop/scripting/scripting.h"

namespace tests {

	workshop::action_result scripting_try ( workshop::action_registry& registry, workshop::action_context& at, const stock::text& folder, const char* name, const char* letters );

	void scripting_reads_lines_and_kept_names ( check& report );

	void scripting_runs_edits_as_one_step ( check& report );

	void scripting_takes_back_a_refused_step ( check& report );

	void scripting_closes_the_step_before_other_actions ( check& report );

	void scripting_tests ( suite& into );

}