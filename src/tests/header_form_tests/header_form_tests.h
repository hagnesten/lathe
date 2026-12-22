#pragma once

#include "tests/language_tests/language_tests.h"

namespace tests {

	void partials_are_declared_before_they_are_defined ( check& report );

	void specializations_outlive_a_later_template_body ( check& report );

	void auto_takes_a_braced_value ( check& report );

	void namespaces_have_other_names ( check& report );

	void linkage_without_braces_only_declares ( check& report );

	void parameters_carry_attributes ( check& report );

	void typename_starts_a_value_parameter ( check& report );

	void closing_angles_end_two_lists ( check& report );

	void vector_calls_are_a_type_of_their_own ( check& report );

	void header_form_tests ( suite& into );

}