#pragma once

#include "tests/suite/suite.h"
#include "tests/journal_tests/journal_tests.h"
#include "workshop/actions/actions.h"

namespace tests {

	void registry_runs_commands_as_steps ( check& report );

	void registry_refuses_what_it_cannot_run ( check& report );

	void registry_describes_tools_for_mcp ( check& report );

	void registry_finds_actions ( check& report );

	void registry_builds_actions_from_rows ( check& report );

	void registry_reads_back_built_lines ( check& report );

	void registry_tests ( suite& into );

}