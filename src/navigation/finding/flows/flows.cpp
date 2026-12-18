#include "navigation/finding/flows/flows.h"
#include "stock/containers/heap/heap.h"

void navigation::flows_build ( const grid& in, const grid_cell* targets, int32_t count, flow_field& out ) {

	int32_t total = in.width * in.height;
	stock::heap < flow_open > open;

	out.width = in.width;
	out.height = in.height;
	out.distance.fill ( total, FLOWS_UNREACHED );
	out.step_x.fill ( total, 0 );
	out.step_y.fill ( total, 0 );

	auto before = [ ] ( const flow_open& a, const flow_open& b ) {

		return a.distance < b.distance || ( a.distance == b.distance && a.cell < b.cell );

	};

	for ( int32_t i = 0; targets && i < count; i++ ) {

		if ( grids_get ( in, targets [ i ].x, targets [ i ].y ) == GRIDS_BLOCKED )
			continue;

		int32_t cell = targets [ i ].x + targets [ i ].y * in.width;

		if ( out.distance [ cell ] == 0 )
			continue;

		out.distance [ cell ] = 0;
		open.push ( flow_open { 0, cell }, before );

	}

	while ( !open.empty ( ) ) {

		flow_open top = open.pop ( before );

		if ( top.distance > out.distance [ top.cell ] )
			continue;

		int32_t x = top.cell % in.width;
		int32_t y = top.cell / in.width;

		for ( int32_t d = 0; d < 8; d++ ) {

			int32_t nx = x + grids_steps_x [ d ];
			int32_t ny = y + grids_steps_y [ d ];

			if ( grids_get ( in, nx, ny ) == GRIDS_BLOCKED || !grids_can_step ( in, nx, ny, -grids_steps_x [ d ], -grids_steps_y [ d ] ) )
				continue;

			int32_t next = nx + ny * in.width;
			int32_t reached = top.distance + grids_step_cost ( in, nx, ny, -grids_steps_x [ d ], -grids_steps_y [ d ] );

			if ( out.distance [ next ] != FLOWS_UNREACHED && reached >= out.distance [ next ] )
				continue;

			out.distance [ next ] = reached;
			open.push ( flow_open { reached, next }, before );

		}

	}

	for ( int32_t cell = 0; cell < total; cell++ ) {

		if ( out.distance [ cell ] <= 0 )
			continue;

		int32_t x = cell % in.width;
		int32_t y = cell / in.width;
		int32_t best = -1;
		int32_t best_total = 0;

		for ( int32_t d = 0; d < 8; d++ ) {

			int32_t dx = grids_steps_x [ d ];
			int32_t dy = grids_steps_y [ d ];

			if ( !grids_can_step ( in, x, y, dx, dy ) )
				continue;

			int32_t there = out.distance [ ( x + dx ) + ( y + dy ) * in.width ];

			if ( there == FLOWS_UNREACHED )
				continue;

			int32_t through = there + grids_step_cost ( in, x, y, dx, dy );

			if ( best < 0 || through < best_total ) {

				best = d;
				best_total = through;

			}

		}

		if ( best >= 0 ) {

			out.step_x [ cell ] = static_cast < int8_t > ( grids_steps_x [ best ] );
			out.step_y [ cell ] = static_cast < int8_t > ( grids_steps_y [ best ] );

		}

	}

}

int32_t navigation::flows_distance ( const flow_field& field, grid_cell at ) {

	if ( at.x < 0 || at.y < 0 || at.x >= field.width || at.y >= field.height )
		return FLOWS_UNREACHED;

	return field.distance [ at.x + at.y * field.width ];

}

navigation::grid_cell navigation::flows_next ( const flow_field& field, grid_cell at ) {

	if ( flows_distance ( field, at ) <= 0 )
		return at;

	int32_t cell = at.x + at.y * field.width;

	return grid_cell { at.x + field.step_x [ cell ], at.y + field.step_y [ cell ] };

}

bool navigation::flows_walk ( const flow_field& field, grid_cell from, int32_t steps_most, stock::list < grid_cell >& out ) {

	out.clear ( );

	if ( flows_distance ( field, from ) == FLOWS_UNREACHED )
		return false;

	grid_cell at = from;

	out.push ( at );

	for ( int32_t i = 0; i < steps_most && flows_distance ( field, at ) > 0; i++ ) {

		grid_cell next = flows_next ( field, at );

		if ( next.x == at.x && next.y == at.y )
			return false;

		at = next;
		out.push ( at );

	}

	return flows_distance ( field, at ) == 0;

}