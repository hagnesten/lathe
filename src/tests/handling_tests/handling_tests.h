#pragma once

#include "tests/shell_tools/shell_tools.h"

namespace tests {

	void handling_makes_and_moves_files ( check& report );

	void handling_drags_flat_things ( check& report );

	void handling_lists_components ( check& report );

	void handling_closes_and_opens_tabs ( check& report );

	void handling_finds_declarations ( check& report );

	void handling_goes_to_code ( check& report );

	void handling_opens_the_code_menu ( check& report );

	void handling_changes_code_colors ( check& report );

	void handling_changes_editor_colors ( check& report );

	void handling_press ( workshop::shell& made, float x, float y, bool right, bool middle );

	void handling_tests ( suite& into );

}