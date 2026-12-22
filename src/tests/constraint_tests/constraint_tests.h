#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void constraints_order_function_templates ( check& report );

	void constraints_choose_class_and_variable_templates ( check& report );

	void constraints_choose_member_functions ( check& report );

	void constraints_refuse_what_they_exclude ( check& report );

	void constraint_tests ( suite& into );

}