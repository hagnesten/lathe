#pragma once

#include "tests/suite/suite.h"
#include "tests/compile_back_tests/compile_back_tests.h"

namespace tests {

	int32_t inlining_calls ( const back_program& program, const char* name );

	int32_t inlining_generated ( const back_program& program, const char* part );

	void small_functions_take_the_place_of_their_calls ( check& report );

	void functions_that_must_stay_are_called ( check& report );

	void inlined_functions_keep_their_meaning ( check& report );

	void calls_that_fold_away_count_for_less ( check& report );

	void large_copies_count_for_their_size ( check& report );

	void inlined_code_keeps_its_own_lines ( check& report );

	void inlining_tests ( suite& into );

}