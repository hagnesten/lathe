#pragma once

#include "tests/language_tests/language_tests.h"

namespace tests {

	void decltype_keeps_the_type_and_the_value_category ( check& report );

	void decltype_auto_returns_what_it_names ( check& report );

	void auto_takes_patterns_and_functions ( check& report );

	void deduction_converts_pointers_and_bases ( check& report );

	void packs_deduce_inside_patterns ( check& report );

	void template_parameters_that_are_templates_deduce ( check& report );

	void bindings_name_tuple_elements ( check& report );

	void bindings_copy_or_refer_to_the_whole ( check& report );

	void dependent_names_reach_member_templates ( check& report );

	void bindings_refuse_the_wrong_count ( check& report );

	void noexcept_of_a_function_type_is_deduced ( check& report );

	void deduced_tests ( suite& into );

}