#pragma once

#include "tests/compile_back_tests/compile_back_tests.h"

namespace tests {

	struct deciding_place {

		float x = 0.0f;
		float y = 0.0f;
		int32_t count = 0;

	};

	int32_t deciding_branches ( const code::ir_function& from );

	void values_are_chosen_without_a_branch ( check& report );

	void only_finished_values_are_chosen ( check& report );

	void the_smaller_and_larger_float_need_no_branch ( check& report );

	void chosen_places_are_not_read_again ( check& report );

	void deciding_tests ( suite& into );

}