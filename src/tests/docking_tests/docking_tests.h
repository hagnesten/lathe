#pragma once

#include "tests/suite/suite.h"
#include "workshop/docking/docking.h"

namespace tests {

	int32_t docking_group_of ( const workshop::dock_layout& layout, workshop::dock_view view );

	void docking_moves_views_between_groups ( check& report );

	void docking_splits_and_collapses ( check& report );

	void docking_closes_and_shows_views ( check& report );

	void docking_views_are_all_in_the_table ( check& report );

	void docking_writes_and_reads_workspaces ( check& report );

	void docking_refuses_broken_workspaces ( check& report );

	void docking_finds_where_a_tab_drops ( check& report );

	void docking_keeps_views_in_their_own_windows ( check& report );

	void docking_tests ( suite& into );

}