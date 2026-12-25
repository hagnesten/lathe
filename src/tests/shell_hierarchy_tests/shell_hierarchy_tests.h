#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void shell_moving_under_a_parent_keeps_the_place ( check& report );

	void shell_hierarchy_reorders_children_at_row_edges ( check& report );

	void shell_hierarchy_keeps_top_entities_in_order ( check& report );

	void shell_hierarchy_searches_renames_and_drags ( check& report );

	void shell_hierarchy_shows_picked_columns ( check& report );

	void shell_hierarchy_tests ( suite& into );

}