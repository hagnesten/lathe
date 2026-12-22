#pragma once

#include "tests/language_tests/language_tests.h"

namespace tests {

	void library_functions_run_at_compile_time ( check& report );

	void library_functions_are_called_by_name ( check& report );

	void interlocked_functions_return_the_old_value ( check& report );

	void bit_functions_give_known_values ( check& report );

	void wide_arithmetic_gives_known_values ( check& report );

	void padding_is_zeroed ( check& report );

	void code_knows_when_it_runs_at_compile_time ( check& report );

	void signaling_nans_keep_their_bits ( check& report );

	void functions_know_their_caller ( check& report );

	void supplied_tests ( suite& into );

}