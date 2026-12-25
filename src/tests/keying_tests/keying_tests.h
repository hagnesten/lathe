#pragma once

#include "tests/suite/suite.h"
#include "workshop/keying/keying.h"
#include "workshop/shell/shell.h"

namespace tests {

	void keying_sets_saves_and_loads_shortcuts ( check& report );

	void keying_view_edits_shortcuts ( check& report );

	void keying_resets_shortcuts ( check& report );

	void keying_exports_and_imports ( check& report );

	void keying_view_finds_by_keys ( check& report );

	const gui::node* keying_button ( const workshop::shell& made, const char* words );

	void keying_tests ( suite& into );

}