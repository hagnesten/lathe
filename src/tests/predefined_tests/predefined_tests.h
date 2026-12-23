#pragma once

#include "tests/suite/suite.h"
#include "os/process/machine/machine.h"

namespace tests {

	struct predefined_sample {

		const char* macro;
		const char* letters;

	};

	bool predefined_compiles ( const char* letters, const char* language, os::system_kind system, bool hosted, check& report );

	void predefined_features_are_there ( check& report );

	void predefined_macros_follow_the_language_and_the_system ( check& report );

	void words_of_windows_are_plain_names_elsewhere ( check& report );

	void library_calls_take_a_list_of_arguments ( check& report );

	void predefined_tests ( suite& into );

}