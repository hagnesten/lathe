#pragma once

#include "tests/suite/suite.h"
#include "workshop/shell/shell.h"

namespace tests {

	void choosing_actions_select_destroy_and_group ( check& report );

	void choosing_hierarchy_takes_control_and_shift ( check& report );

	void choosing_scene_view_boxes_adds_and_moves_many ( check& report );

	void choosing_inspector_edits_every_selected ( check& report );

	void choosing_table_lists_rows_and_edits_cells ( check& report );

	void choosing_frame ( workshop::shell& made, float x, float y, bool down, bool shift, bool control );

	bool choosing_near ( double a, double b );

	void choosing_tests ( suite& into );

}