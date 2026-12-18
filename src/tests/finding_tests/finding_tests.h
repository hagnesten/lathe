#pragma once

#include "tests/suite/suite.h"
#include "navigation/finding/grids/grids.h"
#include "navigation/meshes/mesh/mesh.h"
#include "stock/math/vectors/vectors.h"
#include "stock/containers/list/list.h"

#define FINDING_SAMPLES 16
#define FINDING_STRAIGHT 0.01f

namespace tests {

	void finding_walled_grid ( navigation::grid& into );

	float finding_box_distance ( stock::vector3 point, float x0, float z0, float x1, float z1 );

	bool finding_straight ( const stock::list < stock::vector3 >& corners );

	bool finding_segment_walkable ( const navigation::mesh_view& view, stock::vector3 from, stock::vector3 to );

	void finding_paths_go_around_a_hole ( check& report );

	void finding_paths_fail_when_cut_off ( check& report );

	void finding_paths_hug_corners_at_the_agent_radius ( check& report );

	void finding_paths_from_an_edge_go_straight ( check& report );

	void finding_areas_and_links_change_routes ( check& report );

	void finding_grid_paths_go_around_walls_without_cutting_corners ( check& report );

	void finding_flows_agree_with_grid_paths ( check& report );

	void finding_tests ( suite& into );

}