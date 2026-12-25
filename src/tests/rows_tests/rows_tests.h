#pragma once

#include "tests/suite/suite.h"
#include "workshop/shell/shell.h"

namespace tests {

	void rows_change_with_undo ( check& report );

	void rows_say_what_is_wrong ( check& report );

	void rows_view_shows_and_changes_a_table ( check& report );

	const gui::node* rows_curve_node ( const workshop::shell& made, bool small, int32_t skip );

	void rows_view_draws_and_bends_curves ( check& report );

	void rows_view_keeps_long_tables_quick ( check& report );

	void rows_tests ( suite& into );

}