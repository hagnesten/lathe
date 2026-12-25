#pragma once

#include "tests/suite/suite.h"
#include "code/reflect/declarations/declarations.h"

namespace tests {

	bool declarations_read ( const char* letters, code::declared_unit& unit, code::problems& report );

	const code::declared_member* declarations_member ( const code::declaration& in, const char* name );

	void declarations_read_components_and_systems ( check& report );

	void declarations_read_enums_nesting_and_templates ( check& report );

	void declarations_keep_methods_and_templates_when_asked ( check& report );

	void declarations_report_what_they_cannot_read ( check& report );

	void declarations_survive_any_tokens ( check& report );

	void declarations_tests ( suite& into );

}