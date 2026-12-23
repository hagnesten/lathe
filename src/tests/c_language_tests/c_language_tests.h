#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void c_language_runs ( const char* letters, const char* language, const char* what, check& report );

	void c_language_program ( const char* letters, const char* language, int32_t status, check& report );

	void c_language_said ( const char* letters, const char* language, const char* message, int32_t line, int32_t column, bool refused, check& report );

	void c_language_refuses ( const char* letters, const char* message, int32_t line, int32_t column, check& report );

	void c_language_warns ( const char* letters, const char* message, int32_t line, int32_t column, check& report );

	void c_initializers_fill_what_they_name ( check& report );

	void c_tags_and_names_live_apart ( check& report );

	void c_functions_follow_old_and_new_declarations ( check& report );

	void c_arrays_take_lengths_at_run_time ( check& report );

	void c_statements_give_values_and_jump_by_address ( check& report );

	void c_values_convert_as_c_says ( check& report );

	void c_atomic_values_change_in_one_step ( check& report );

	void c_programs_use_the_c_library ( check& report );

	void c_23_has_its_own_words ( check& report );

	void c_literals_say_how_long_they_last ( check& report );

	void c_23_headers_are_there_everywhere ( check& report );

	void c_math_follows_the_type_it_is_given ( check& report );

	void c_mistakes_are_refused ( check& report );

	void c_language_tests ( suite& into );

}