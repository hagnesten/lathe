#pragma once

#include "tests/suite/suite.h"

namespace tests {

	extern const char guards_shared [ ];

	void guards_check ( const char* letters, const char* wanted, const char* clause, check& report );

	void guards_catch_faults_and_raised_codes ( check& report );

	void guards_ask_every_filter_in_order ( check& report );

	void guards_finish_on_every_way_out ( check& report );

	void guards_finish_while_unwinding ( check& report );

	void guards_leave_a_finally_that_was_called ( check& report );

	void guards_let_a_filter_repair_and_continue ( check& report );

	void guards_keep_what_the_function_was_given ( check& report );

	void guards_are_refused_with_reasons ( check& report );

	void guards_tests ( suite& into );

}