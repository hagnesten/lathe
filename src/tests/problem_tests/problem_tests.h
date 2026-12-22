#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void problems_expect ( const char* letters, const char* wanted, check& report );

	void problems_say_where_templates_are_used ( check& report );

	void problems_name_the_templates_being_made ( check& report );

	void problems_leave_out_long_trails ( check& report );

	void problem_tests ( suite& into );

}