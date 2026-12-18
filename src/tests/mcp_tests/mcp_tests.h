#pragma once

#include "tests/suite/suite.h"
#include "tests/journal_tests/journal_tests.h"
#include "workshop/mcp/mcp.h"

namespace tests {

	stock::text mcp_ask ( workshop::mcp_server& server, const char* line );

	void mcp_answers_initialize_and_lists_tools ( check& report );

	void mcp_calls_actions_and_keeps_a_feed ( check& report );

	void mcp_answers_mistakes_with_errors ( check& report );

	void mcp_tests ( suite& into );

}