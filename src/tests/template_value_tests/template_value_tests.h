#pragma once

#include "tests/language_tests/language_tests.h"

namespace tests {

	void addresses_are_template_arguments ( check& report );

	void classes_and_floats_are_template_arguments ( check& report );

	void template_values_choose_partials_and_give_their_types ( check& report );

	void strings_name_types_through_literal_operators ( check& report );

	void template_values_are_named_as_msvc_names_them ( check& report );

	void template_values_are_checked ( check& report );

	void template_value_tests ( suite& into );

}