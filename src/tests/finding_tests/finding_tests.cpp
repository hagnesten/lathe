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

float tests::finding_box_distance ( stock::vector3 point, float x0, float z0, float x1, float z1 ) {

	float dx = stock::max ( stock::max ( x0 - point.x, point.x - x1 ), 0.0f );
	float dz = stock::max ( stock::max ( z0 - point.z, point.z - z1 ), 0.0f );

	return stock::sqrt ( dx * dx + dz * dz );

}

bool tests::finding_straight ( const stock::list < stock::vector3 >& corners ) {

	if ( corners.count ( ) < 2 )
		return false;

	stock::vector3 from = corners [ 0 ];
	stock::vector3 to = corners.back ( );
	float span = stock::sqrt ( ( to.x - from.x ) * ( to.x - from.x ) + ( to.z - from.z ) * ( to.z - from.z ) );

	for ( const stock::vector3& corner : corners )
		if ( !( stock::abs ( navigation::queries_side ( from, to, corner ) ) <= FINDING_STRAIGHT * span ) )
			return false;

	return stock::abs ( navigation::paths_length ( corners ) - span ) < FINDING_STRAIGHT;

}

bool tests::finding_segment_walkable ( const navigation::mesh_view& view, stock::vector3 from, stock::vector3 to ) {

	float height = 0.0f;

	for ( int32_t i = 1; i < FINDING_SAMPLES; i++ ) {

		stock::vector3 at = from + ( to - from ) * ( static_cast < float > ( i ) / static_cast < float > ( FINDING_SAMPLES ) );

		if ( !navigation_on ( view, at.x, at.y, at.z, height ) )
			return false;

	}

	return true;

}

void tests::finding_paths_hug_corners_at_the_agent_radius ( check& report ) {

	navigation::source_set scene;
	navigation::mesh built;
	navigation::path_search search;
	navigation::path_result found;
	const stock::vector3 reach = { 1.0f, 2.0f, 1.0f };

	navigation_box ( scene, -10.0f, -0.5f, -10.0f, 10.0f, 0.0f, 10.0f, 1 );
	navigation_box ( scene, -1.0f, 0.0f, -3.0f, 1.0f, 2.0f, 3.0f, 2 );
	navigation_build ( scene, built );

	navigation::mesh_view view = navigation::mesh_view_of ( built );
	float radius = view.settings.agent_radius;
	float cell = view.settings.cell_size;

	if ( !report.expect ( navigation::paths_find ( view, search, { -5.0f, 0.0f, 0.0f }, { 5.0f, 0.0f, 0.0f }, reach, nullptr, found ) && found.corners.count ( ) >= 4, "a path past a wall standing across the way bends around its end" ) )
		return;

	float shortest = 2.0f * stock::sqrt ( ( 5.0f - 1.0f - radius ) * ( 5.0f - 1.0f - radius ) + ( 3.0f + radius ) * ( 3.0f + radius ) ) + 2.0f * ( 1.0f + radius );
	float length = navigation::paths_length ( found.corners );
	bool hugging = true;
	bool one_side = true;
	bool walkable = true;
	float side = found.corners [ 1 ].z;

	for ( int32_t i = 1; i + 1 < found.corners.count ( ); i++ ) {

		float apart = finding_box_distance ( found.corners [ i ], -1.0f, -3.0f, 1.0f, 3.0f );

		hugging = hugging && apart > radius - cell && apart < radius + 2.0f * cell;
		one_side = one_side && found.corners [ i ].z * side > 0.0f;

	}

	for ( int32_t i = 0; i + 1 < found.corners.count ( ); i++ )
		walkable = walkable && finding_segment_walkable ( view, found.corners [ i ], found.corners [ i + 1 ] );

	stock::writer line;

	line.add ( "it is no longer than the way around the wall grown by the agent's radius, " ).fixed ( shortest, 2 ).add ( " meters, give or take a cell: " ).fixed ( length, 2 );
	report.expect ( length > shortest - 2.0f * cell && length < shortest + 2.0f * cell, line.get ( ) );
	report.expect ( hugging && one_side, "every bend sits at the wall's corners, the agent's radius away from it, all on one side" );
	report.expect ( walkable, "and every straight stretch between bends lies on the mesh" );

}

void tests::finding_paths_from_an_edge_go_straight ( check& report ) {

	navigation::source_set floor;
	navigation::mesh built;
	navigation::path_search search;
	navigation::path_result found;
	const stock::vector3 reach = { 1.0f, 2.0f, 1.0f };
	const stock::vector3 targets [ 4 ] = { { -8.0f, 0.0f, -8.0f }, { 8.0f, 0.0f, 8.0f }, { -8.0f, 0.0f, 8.0f }, { 8.0f, 0.0f, -8.0f } };
	int32_t tried = 0;
	int32_t straight = 0;

	navigation_box ( floor, -10.0f, -0.5f, -10.0f, 10.0f, 0.0f, 10.0f, 1 );
	navigation_build ( floor, built );

	navigation::mesh_view view = navigation::mesh_view_of ( built );

	for ( int32_t l = 0; l < view.link_count; l++ ) {

		const navigation::mesh_link& link = view.links [ l ];
		const stock::vector3 starts [ 3 ] = { link.left, link.right, ( link.left + link.right ) * 0.5f };

		if ( link.kind == MESH_LINK_JUMP )
			continue;

		for ( const stock::vector3& start : starts ) {

			for ( const stock::vector3& target : targets ) {

				tried++;

				if ( !navigation::paths_find ( view, search, start, target, reach, nullptr, found ) )
					continue;

				if ( finding_straight ( found.corners ) )
					straight++;

			}

		}

	}

	stock::writer line;

	line.add ( "on an open floor, a path that starts on an edge between two polygons, or at either end of one, goes straight to its target: " ).number ( straight ).add ( " of " ).number ( tried );
	report.expect ( tried > 0 && straight == tried, line.get ( ) );

}

void tests::finding_areas_and_links_change_routes ( check& report ) {

	navigation::source_set floor;
	navigation::mesh built;
	navigation::path_search search;
	navigation::path_result found;
	physics::pose middle;
	float costs [ SOURCES_AREAS ] = { };
	const stock::vector3 reach = { 1.0f, 2.0f, 1.0f };

	navigation_box ( floor, -6.0f, -0.5f, -4.0f, 6.0f, 0.0f, 4.0f, 1 );
	middle.position = { 0.0f, 0.0f, -1.0f };
	navigation::sources_add_volume ( floor, middle, { 1.0f, 1.0f, 3.0f }, 2, 2 );
	navigation::mesh_costs_default ( costs );
	costs [ 2 ] = 10.0f;
	navigation::tiles_build_all ( navigation::mesh_settings ( ), costs, floor, built );

	navigation::mesh_view view = navigation::mesh_view_of ( built );
	float highest = -10.0f;

	navigation::paths_find ( view, search, { -4.0f, 0.0f, 0.0f }, { 4.0f, 0.0f, 0.0f }, reach, nullptr, found );

	for ( const stock::vector3& corner : found.corners )
		highest = stock::max ( highest, corner.z );

	report.expect ( found.found && highest > 1.9f, "a path goes around a strip of ground that costs ten times as much, through the gap beside it" );

	costs [ 2 ] = 1.0f;
	report.expect ( navigation::paths_find ( view, search, { -4.0f, 0.0f, 0.0f }, { 4.0f, 0.0f, 0.0f }, reach, costs, found ) && finding_straight ( found.corners ), "and straight across it when the strip costs no more than the rest" );

	costs [ 2 ] = 10.0f;
	costs [ SOURCES_AREA_WALK ] = 20.0f;
	report.expect ( navigation::paths_find ( view, search, { -4.0f, 0.0f, 0.0f }, { 4.0f, 0.0f, 0.0f }, reach, costs, found ) && finding_straight ( found.corners ), "or when the ground around it costs more" );

	costs [ SOURCES_AREA_WALK ] = 1.0f;
	costs [ 2 ] = MESH_BLOCKED;

	navigation::source_set closed;
	navigation::mesh sealed;

	navigation_box ( closed, -6.0f, -0.5f, -4.0f, 6.0f, 0.0f, 4.0f, 1 );
	middle.position = { 0.0f, 0.0f, 0.0f };
	navigation::sources_add_volume ( closed, middle, { 1.0f, 1.0f, 5.0f }, 2, 2 );
	navigation::tiles_build_all ( navigation::mesh_settings ( ), costs, closed, sealed );
	view = navigation::mesh_view_of ( sealed );
	report.expect ( !navigation::paths_find ( view, search, { -4.0f, 0.0f, 0.0f }, { 4.0f, 0.0f, 0.0f }, reach, nullptr, found ), "a blocked strip right across the floor leaves no way through" );

	navigation::source_set apart;
	navigation::mesh linked;

	navigation_box ( apart, -6.0f, -0.5f, -3.0f, -1.0f, 0.0f, 3.0f, 1 );
	navigation_box ( apart, 1.0f, -0.5f, -3.0f, 6.0f, 0.0f, 3.0f, 2 );
	navigation::sources_add_jump ( apart, { -1.6f, 0.0f, 0.0f }, { 1.6f, 0.0f, 0.0f }, false, SOURCES_AREA_WALK, 3 );
	navigation_build ( apart, linked );
	view = navigation::mesh_view_of ( linked );

	bool jumped = navigation::paths_find ( view, search, { -4.0f, 0.0f, 1.0f }, { 4.0f, 0.0f, 1.0f }, reach, nullptr, found );
	bool through = false;

	for ( int32_t polygon : found.corridor )
		through = through || view.polygons [ polygon ].kind == MESH_POLYGON_JUMP;

	report.expect ( jumped && through && found.corners.count ( ) >= 4, "a link across a gap carries a path over it, bending to the link's two ends" );
	report.expect ( !navigation::paths_find ( view, search, { 4.0f, 0.0f, 1.0f }, { -4.0f, 0.0f, 1.0f }, reach, nullptr, found ), "but a one-way link carries no path back" );

	navigation::source_set both;
	navigation::mesh twice;

	navigation_box ( both, -6.0f, -0.5f, -3.0f, -1.0f, 0.0f, 3.0f, 1 );
	navigation_box ( both, 1.0f, -0.5f, -3.0f, 6.0f, 0.0f, 3.0f, 2 );
	navigation::sources_add_jump ( both, { -1.6f, 0.0f, 0.0f }, { 1.6f, 0.0f, 0.0f }, true, SOURCES_AREA_WALK, 3 );
	navigation_build ( both, twice );
	view = navigation::mesh_view_of ( twice );
	report.expect ( navigation::paths_find ( view, search, { 4.0f, 0.0f, 1.0f }, { -4.0f, 0.0f, 1.0f }, reach, nullptr, found ), "while a two-way link does" );

}

void tests::finding_tests ( suite& into ) {

	into.add ( "finding_paths_go_around_a_hole", finding_paths_go_around_a_hole );
	into.add ( "finding_paths_fail_when_cut_off", finding_paths_fail_when_cut_off );
	into.add ( "finding_paths_hug_corners_at_the_agent_radius", finding_paths_hug_corners_at_the_agent_radius );
	into.add ( "finding_paths_from_an_edge_go_straight", finding_paths_from_an_edge_go_straight );
	into.add ( "finding_areas_and_links_change_routes", finding_areas_and_links_change_routes );
	into.add ( "finding_grid_paths_go_around_walls_without_cutting_corners", finding_grid_paths_go_around_walls_without_cutting_corners );
	into.add ( "finding_flows_agree_with_grid_paths", finding_flows_agree_with_grid_paths );

}