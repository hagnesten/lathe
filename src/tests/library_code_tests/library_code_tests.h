#pragma once

#include "tests/suite/suite.h"

#define LIBRARY_CODE_MOST_CALLS 10

namespace tests {

	struct library_code_call {

		const char* name;
		int32_t wanted;
		const char* message;

	};

	void library_code_same ( const char* letters, const library_code_call ( & calls ) [ LIBRARY_CODE_MOST_CALLS ], check& report );

	void classes_inside_templates_are_made_when_used ( check& report );

	void references_and_deduced_names_take_parentheses_and_braces ( check& report );

	void built_in_type_changes_follow_the_standard_ones ( check& report );

	void templates_of_a_real_library_are_understood ( check& report );

	void built_in_questions_about_real_numbers ( check& report );

	void alloca_takes_memory_from_the_stack ( check& report );

	void built_in_atomics_take_whole_objects ( check& report );

	void built_in_places_name_the_caller ( check& report );

	void library_code_tests ( suite& into );

}