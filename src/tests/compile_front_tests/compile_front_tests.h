#pragma once

#include "tests/suite/suite.h"
#include "code/compile/front/expand/expand.h"

namespace tests {

	stock::text front_spell ( const code::expander& from );

	bool front_expand ( const char* letters, stock::text& spelled, code::problems& report );

	bool front_has_problem ( const code::problems& report, int32_t line, int32_t column, const char* part );

	void names_intern_once_and_keep_keywords_first ( check& report );

	void expand_replaces_object_and_function_macros ( check& report );

	void expand_stringizes_and_pastes ( check& report );

	void expand_paints_names_that_would_recurse ( check& report );

	void expand_spreads_variadic_arguments ( check& report );

	void expand_evaluates_conditions ( check& report );

	void expand_reports_errors_with_places ( check& report );

	void expand_includes_files_once ( check& report );

	void expand_refuses_runaway_input ( check& report );

	void expand_survives_mutated_source ( check& report );

	void compile_front_tests ( suite& into );

}