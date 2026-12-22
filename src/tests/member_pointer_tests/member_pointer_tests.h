#pragma once

#include "tests/language_tests/language_tests.h"

namespace tests {

	void member_pointers_reach_fields_and_functions ( check& report );

	void member_pointers_cross_virtual_bases ( check& report );

	void member_pointers_choose_overloads_and_deduce ( check& report );

	void member_pointers_are_constants ( check& report );

	void member_pointers_refuse_what_they_cannot_reach ( check& report );

	void member_pointer_tests ( suite& into );

}