#pragma once

#include "tests/suite/suite.h"
#include "navigation/finding/grids/grids.h"

namespace tests {

	void finding_walled_grid ( navigation::grid& into );

	void finding_paths_go_around_a_hole ( check& report );

	void finding_paths_fail_when_cut_off ( check& report );

	void finding_grid_paths_go_around_walls_without_cutting_corners ( check& report );

	void finding_flows_agree_with_grid_paths ( check& report );

	void finding_tests ( suite& into );

}