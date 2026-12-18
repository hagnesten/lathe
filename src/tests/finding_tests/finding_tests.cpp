#include "tests/finding_tests/finding_tests.h"
#include "tests/navigation_tests/navigation_tests.h"
#include "navigation/finding/paths/paths.h"
#include "navigation/finding/flows/flows.h"
#include "navigation/meshes/queries/queries.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void tests::finding_walled_grid ( navigation::grid& into ) {

	navigation::grids_start ( into, 10, 10, 1 );

	for ( int32_t y = 0; y < 9; y++ )
		navigation::grids_set ( into, 5, y, GRIDS_BLOCKED );

}

void tests::finding_paths_go_around_a_hole ( check& report ) {

	navigation::source_set floor;
	navigation::mesh built;
	navigation::path_search search;
	navigation::path_result found;

	navigation_box ( floor, -5.0f, -0.5f, -5.0f, 5.0f, 0.0f, -1.0f, 1 );
	navigation_box ( floor, -5.0f, -0.5f, 1.0f, 5.0f, 0.0f, 5.0f, 2 );
	navigation_box ( floor, -5.0f, -0.5f, -1.0f, -1.0f, 0.0f, 1.0f, 3 );
	navigation_box ( floor, 1.0f, -0.5f, -1.0f, 5.0f, 0.0f, 1.0f, 4 );
	navigation_build ( floor, built );

	navigation::mesh_view view = navigation::mesh_view_of ( built );
	const stock::vector3 reach = { 1.0f, 2.0f, 1.0f };

	if ( !report.expect ( navigation::paths_find ( view, search, { -3.0f, 0.0f, 0.0f }, { 3.0f, 0.0f, 0.0f }, reach, nullptr, found ) && found.found, "a path is found across a floor with a hole between the ends" ) )
		return;

	float length = navigation::paths_length ( found.corners );
	bool on_floor = true;
	float height = 0.0f;

	for ( const stock::vector3& corner : found.corners )
		on_floor = on_floor && navigation_on ( view, corner.x, corner.y, corner.z, height );

	stock::writer line;

	line.add ( "it bends around the hole at its widened corners, about 7.05 meters for 6 straight across, in " ).number ( found.corners.count ( ) ).add ( " corners: " ).real ( length );
	report.expect ( found.corners.count ( ) >= 3 && length > 6.6f && length < 7.6f, line.get ( ) );
	report.expect ( on_floor && found.corridor.count ( ) >= 2 && found.corridor [ 0 ] == found.start && found.corridor.back ( ) == found.end, "every corner lies on the walkable floor, and the corridor runs from the start polygon to the end one" );

	navigation::path_result again;

	navigation::paths_find ( view, search, { -3.0f, 0.0f, 0.0f }, { 3.0f, 0.0f, 0.0f }, reach, nullptr, again );
	report.expect ( again.corners.count ( ) == found.corners.count ( ) && navigation::paths_length ( again.corners ) == length, "and the same search again gives the same path, bit for bit" );

	navigation::path_result straight;

	report.expect ( navigation::paths_find ( view, search, { -3.0f, 0.0f, -3.0f }, { 3.0f, 0.0f, -3.0f }, reach, nullptr, straight ) && straight.corners.count ( ) == 2 && stock::abs ( navigation::paths_length ( straight.corners ) - 6.0f ) < 0.05f, "with nothing in the way, a path is its two ends" );

}

void tests::finding_paths_fail_when_cut_off ( check& report ) {

	navigation::source_set floors;
	navigation::mesh built;
	navigation::path_search search;
	navigation::path_result found;
	const stock::vector3 reach = { 1.0f, 2.0f, 1.0f };

	navigation_box ( floors, -6.0f, -0.5f, -2.0f, -2.0f, 0.0f, 2.0f, 1 );
	navigation_box ( floors, 2.0f, -0.5f, -2.0f, 6.0f, 0.0f, 2.0f, 2 );
	navigation_build ( floors, built );

	navigation::mesh_view view = navigation::mesh_view_of ( built );

	report.expect ( !navigation::paths_find ( view, search, { -4.0f, 0.0f, 0.0f }, { 4.0f, 0.0f, 0.0f }, reach, nullptr, found ) && !found.found, "no path joins two floors with a gap between them" );
	report.expect ( navigation::paths_find ( view, search, { -4.0f, 0.0f, -1.0f }, { -3.0f, 0.0f, 1.0f }, reach, nullptr, found ) && found.found, "but each floor still has its own paths" );

	float closed [ SOURCES_AREAS ] = { };

	navigation::mesh_costs_default ( closed );
	closed [ SOURCES_AREA_WALK ] = MESH_BLOCKED;
	report.expect ( !navigation::paths_find ( view, search, { -4.0f, 0.0f, -1.0f }, { -3.0f, 0.0f, 1.0f }, reach, closed, found ), "and an area costed as blocked is never walked" );

}

void tests::finding_grid_paths_go_around_walls_without_cutting_corners ( check& report ) {

	navigation::grid field;
	navigation::grid_search search;
	stock::list < navigation::grid_cell > path;
	int32_t cost = 0;

	finding_walled_grid ( field );

	if ( !report.expect ( navigation::grids_find ( field, search, { 0, 0 }, { 9, 0 }, path, cost ), "a grid path is found around a wall with a gap at its top" ) )
		return;

	bool joined = true;
	bool fair = true;

	for ( int32_t i = 0; i + 1 < path.count ( ); i++ ) {

		int32_t dx = path [ i + 1 ].x - path [ i ].x;
		int32_t dy = path [ i + 1 ].y - path [ i ].y;

		joined = joined && stock::abs ( dx ) <= 1 && stock::abs ( dy ) <= 1 && ( dx != 0 || dy != 0 );
		fair = fair && navigation::grids_can_step ( field, path [ i ].x, path [ i ].y, dx, dy );

	}

	stock::writer line;

	line.add ( "its cost is the least there is, 228 in tenths of a step: " ).number ( cost );
	report.expect ( cost == 228, line.get ( ) );
	report.expect ( joined && fair && path [ 0 ].x == 0 && path.back ( ).x == 9, "each step goes to a neighbor, and no diagonal cuts past the wall's end" );

	navigation::grid sealed;

	navigation::grids_start ( sealed, 6, 6, 1 );

	for ( int32_t y = 0; y < 6; y++ )
		navigation::grids_set ( sealed, 3, y, GRIDS_BLOCKED );

	report.expect ( !navigation::grids_find ( sealed, search, { 0, 0 }, { 5, 5 }, path, cost ) && !navigation::grids_find ( field, search, { 0, 0 }, { 5, 0 }, path, cost ), "there is no path past an unbroken wall, nor into a wall" );

	navigation::grids_set ( field, 2, 0, 5 );
	navigation::grids_set ( field, 2, 1, 5 );
	navigation::grids_set ( field, 2, 2, 5 );
	navigation::grids_find ( field, search, { 0, 1 }, { 4, 1 }, path, cost );

	bool around = true;

	for ( const navigation::grid_cell& cell : path )
		around = around && !( cell.x == 2 && cell.y <= 2 );

	report.expect ( around, "costly cells are walked around when a cheaper way is near" );

}

void tests::finding_flows_agree_with_grid_paths ( check& report ) {

	navigation::grid field;
	navigation::grid_search search;
	navigation::flow_field flow;
	stock::list < navigation::grid_cell > path;
	stock::list < navigation::grid_cell > walked;
	int32_t cost = 0;
	const navigation::grid_cell target = { 9, 0 };

	finding_walled_grid ( field );
	navigation::flows_build ( field, &target, 1, flow );
	navigation::grids_find ( field, search, { 0, 0 }, target, path, cost );

	bool same = true;

	for ( int32_t y = 0; y < 10; y++ ) {

		for ( int32_t x = 0; x < 10; x++ ) {

			int32_t there = 0;
			bool reached = navigation::grids_get ( field, x, y ) != GRIDS_BLOCKED && navigation::grids_find ( field, search, { x, y }, target, path, there );

			same = same && ( reached ? navigation::flows_distance ( flow, { x, y } ) == there : navigation::flows_distance ( flow, { x, y } ) == FLOWS_UNREACHED );

		}

	}

	report.expect ( navigation::flows_distance ( flow, { 0, 0 } ) == cost && same, "a flow field holds, at every cell, the cost of the best grid path to the target" );
	report.expect ( navigation::flows_walk ( flow, { 0, 0 }, 100, walked ) && walked.back ( ).x == 9 && walked.back ( ).y == 0, "and following its steps from any cell reaches the target" );

	const navigation::grid_cell two [ 2 ] = { { 0, 9 }, { 9, 0 } };

	navigation::flows_build ( field, two, 2, flow );
	report.expect ( navigation::flows_distance ( flow, { 1, 8 } ) == 14 && navigation::flows_distance ( flow, { 8, 1 } ) == 14, "with two targets, each cell heads to the nearer one" );

}

void tests::finding_tests ( suite& into ) {

	into.add ( "finding_paths_go_around_a_hole", finding_paths_go_around_a_hole );
	into.add ( "finding_paths_fail_when_cut_off", finding_paths_fail_when_cut_off );
	into.add ( "finding_grid_paths_go_around_walls_without_cutting_corners", finding_grid_paths_go_around_walls_without_cutting_corners );
	into.add ( "finding_flows_agree_with_grid_paths", finding_flows_agree_with_grid_paths );

}