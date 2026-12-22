#pragma once

#include "tests/language_tests/language_tests.h"

namespace tests {

	void members_of_class_templates_are_defined_outside ( check& report );

	void partial_specializations_choose_by_substitution ( check& report );

	void variable_templates_are_specialized ( check& report );

	void array_lengths_are_deduced ( check& report );

	void class_instances_wait_until_they_are_needed ( check& report );

	void specializing_tests ( suite& into );

}