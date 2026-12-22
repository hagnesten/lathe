#pragma once

#include "tests/language_tests/language_tests.h"

namespace tests {

	void lists_run ( const char* letters, const char* clause, check& report );

	void lists_are_built_from_braces ( check& report );

	void lists_choose_constructors_first ( check& report );

	void lists_rank_by_their_worst_value ( check& report );

	void lists_give_template_arguments ( check& report );

	void lists_keep_their_values_alive ( check& report );

	void lists_of_globals_are_data ( check& report );

	void lists_may_hold_a_length ( check& report );

	void lists_are_checked ( check& report );

	void lists_only_read_for_their_type_call_nothing ( check& report );

	void list_tests ( suite& into );

}