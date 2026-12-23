#pragma once

#include "tests/language_tests/language_tests.h"

namespace tests {

	void constructor_templates_deduce_and_forward ( check& report );

	void conversion_templates_follow_the_target ( check& report );

	void class_arguments_come_from_constructors ( check& report );

	void class_arguments_come_from_guides_and_fields ( check& report );

	void class_arguments_need_values ( check& report );

	void noexcept_asks_what_an_expression_calls ( check& report );

	void parameters_are_seen_after_their_list ( check& report );

	void class_arguments_are_deduced_through_aliases ( check& report );

	void class_arguments_come_from_bases ( check& report );

	void constraints_wait_until_the_arguments_fit ( check& report );

	void guide_tests ( suite& into );

}