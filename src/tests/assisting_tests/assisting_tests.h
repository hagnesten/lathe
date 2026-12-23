#pragma once

#include "tests/suite/suite.h"

#define ASSISTING_TEST_WAIT SUITE_PATIENCE

namespace tests {

	void the_command_of_an_assistant_is_cut_into_words ( check& report );

	void an_assistant_is_told_how_to_reach_the_tools ( check& report );

	void a_welcomed_tool_edits_without_being_let_in ( check& report );

	void an_assistant_answers_and_leaves_nothing_behind ( check& report );

	void assisting_tests ( suite& into );

}