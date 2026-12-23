#pragma once

#include "tests/suite/suite.h"
#include "code/compile/link/coff/coff.h"

namespace tests {

	bool system_names_compile ( const char* letters, code::coff_object& out, check& report );

	void system_names_compare ( const char* letters, const char* names, check& report );

	void system_names_of_types_and_members ( check& report );

	void system_names_of_templates_and_literals ( check& report );

	void system_names_keep_constraints_apart ( check& report );

	void objects_leave_out_what_nothing_uses ( check& report );

	void system_names_carry_tags_and_labels ( check& report );

	void system_names_tests ( suite& into );

}