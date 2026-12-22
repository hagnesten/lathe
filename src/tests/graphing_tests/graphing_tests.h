#pragma once

#include "tests/suite/suite.h"
#include "tests/mixing_tests/mixing_tests.h"

#define GRAPHING_TEST_GRAPH "lathe wires 1\n@1 surface 400.0 0.0\n@1 color from @2\n@2 color 0.0 0.0\n@2 name \"moss\"\n@2 value 0.2 0.4 0.1 1.0\n@3 number 0.0 120.0\n@3 value 0.5\n"

namespace tests {

	bool graphing_bench ( check& report, mixing_bench& made );

	stock::text graphing_file ( const mixing_bench& made );

	void graphing_show ( mixing_bench& made, float width, float height );

	const gui::node* graphing_row ( const mixing_bench& made, const char* words );

	void graphing_dot ( const mixing_bench& made, uint64_t node, bool output, const char* name, float& x, float& y );

	void graphing_drag ( mixing_bench& made, float x0, float y0, float x1, float y1 );

	void graphing_actions_edit_the_file_and_undo ( check& report );

	void graphing_actions_refuse_what_would_break_it ( check& report );

	void graphing_view_drags_wires_and_nodes ( check& report );

	void graphing_view_edits_the_picked_node ( check& report );

	void graphing_view_measures_up ( check& report );

	void graphing_tests ( suite& into );

}