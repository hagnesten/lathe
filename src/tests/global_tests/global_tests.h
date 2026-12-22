#pragma once

#include "tests/language_tests/language_tests.h"

namespace tests {

	void globals_start_before_main_and_end_after_it ( check& report );

	void programs_use_the_c_runtime ( check& report );

	void libraries_start_their_globals ( check& report );

	void globals_that_must_be_constant_are_refused ( check& report );

	void templates_are_instantiated_on_request ( check& report );

	void constructors_are_inherited ( check& report );

	void using_takes_attributes_and_lists ( check& report );

	void global_tests ( suite& into );

}