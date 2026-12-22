#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void constraints_order_function_templates ( check& report );

	void constraints_choose_class_and_variable_templates ( check& report );

	void constraints_choose_member_functions ( check& report );

	void constraints_read_each_condition_alone ( check& report );

	void constraints_drop_types_that_cannot_be_formed ( check& report );

	void functions_with_auto_parameters_are_templates ( check& report );

	void constraints_check_what_auto_stands_for ( check& report );

	void constraints_name_the_parameters ( check& report );

	void constraints_refuse_what_they_exclude ( check& report );

	void constraint_tests ( suite& into );

}