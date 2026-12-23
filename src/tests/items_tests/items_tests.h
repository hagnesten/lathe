#pragma once

#include "tests/shell_tools/shell_tools.h"
#include "tests/suite/suite.h"

namespace tests {

	bool items_line ( const shell_bench& bench, const char* line );

	int32_t items_count ( const workshop::shell& made, gui::node_kind kind, const char* tip );

	const gui::node* items_words ( const workshop::shell& made, const char* words, float beyond );

	void items_change_by_actions ( check& report );

	void items_are_edited_in_the_inspector ( check& report );

	void items_come_in_pages ( check& report );

	void items_tests ( suite& into );

}