#include "navigation/finding/grids/grids.h"
#include "stock/math/scalar/scalar.h"

constinit const int32_t navigation::grids_steps_x [ 8 ] = { 1, 0, -1, 0, 1, -1, -1, 1 };

constinit const int32_t navigation::grids_steps_y [ 8 ] = { 0, 1, 0, -1, 1, 1, -1, -1 };

void navigation::grids_start ( grid& into, int32_t width, int32_t height, uint8_t cost ) {

	into.width = stock::max ( width, 0 );
	into.height = stock::max ( height, 0 );
	into.costs.fill ( into.width * into.height, cost );

}

void navigation::grids_set ( grid& into, int32_t x, int32_t y, uint8_t cost ) {

	if ( x >= 0 && y >= 0 && x < into.width && y < into.height )
		into.costs [ x + y * into.width ] = cost;

}

uint8_t navigation::grids_get ( const grid& from, int32_t x, int32_t y ) {

	if ( x < 0 || y < 0 || x >= from.width || y >= from.height )
		return GRIDS_BLOCKED;

	return from.costs [ x + y * from.width ];

}

bool navigation::grids_can_step ( const grid& in, int32_t x, int32_t y, int32_t dx, int32_t dy ) {

	if ( grids_get ( in, x + dx, y + dy ) == GRIDS_BLOCKED )
		return false;

	if ( dx != 0 && dy != 0 )
		return grids_get ( in, x + dx, y ) != GRIDS_BLOCKED && grids_get ( in, x, y + dy ) != GRIDS_BLOCKED;

	return true;

}

int32_t navigation::grids_step_cost ( const grid& in, int32_t x, int32_t y, int32_t dx, int32_t dy ) {

	return ( dx != 0 && dy != 0 ? GRIDS_DIAGONAL : GRIDS_STRAIGHT ) * static_cast < int32_t > ( grids_get ( in, x + dx, y + dy ) );

}

int32_t navigation::grids_estimate ( int32_t dx, int32_t dy ) {

	int32_t across = stock::abs ( dx );
	int32_t along = stock::abs ( dy );

	return GRIDS_STRAIGHT * stock::max ( across, along ) + ( GRIDS_DIAGONAL - GRIDS_STRAIGHT ) * stock::min ( across, along );

}

bool navigation::grids_find ( const grid& in, grid_search& search, grid_cell from, grid_cell to, stock::list < grid_cell >& out, int32_t& cost ) {

	int32_t total_cells = in.width * in.height;

	out.clear ( );
	cost = 0;

	if ( grids_get ( in, from.x, from.y ) == GRIDS_BLOCKED || grids_get ( in, to.x, to.y ) == GRIDS_BLOCKED )
		return false;

	if ( search.stamp.count ( ) != total_cells ) {

		search.cost.fill ( total_cells, 0 );
		search.parent.fill ( total_cells, GRIDS_NONE );
		search.stamp.fill ( total_cells, 0 );
		search.closed.fill ( total_cells, 0 );
		search.now = 0;

	}

	search.now++;

	if ( search.now == 0 ) {

		for ( uint32_t& one : search.stamp )
			one = 0;

		search.now = 1;

	}

	auto before = [ ] ( const grid_open& a, const grid_open& b ) {

		if ( a.total != b.total )
			return a.total < b.total;

		if ( a.guess != b.guess )
			return a.guess < b.guess;

		return a.cell < b.cell;

	};

	int32_t start = from.x + from.y * in.width;
	int32_t goal = to.x + to.y * in.width;
	int32_t guess = grids_estimate ( to.x - from.x, to.y - from.y );

	search.cost [ start ] = 0;
	search.parent [ start ] = GRIDS_NONE;
	search.stamp [ start ] = search.now;
	search.closed [ start ] = 0;
	search.open.clear ( );
	search.open.push ( grid_open { guess, guess, start }, before );

	bool found = false;

	while ( !search.open.empty ( ) ) {

		grid_open top = search.open.pop ( before );

		if ( search.closed [ top.cell ] || top.total - top.guess > search.cost [ top.cell ] )
			continue;

		if ( top.cell == goal ) {

			found = true;

			break;

		}

		search.closed [ top.cell ] = 1;

		int32_t x = top.cell % in.width;
		int32_t y = top.cell / in.width;

		for ( int32_t d = 0; d < 8; d++ ) {

			int32_t dx = grids_steps_x [ d ];
			int32_t dy = grids_steps_y [ d ];

			if ( !grids_can_step ( in, x, y, dx, dy ) )
				continue;

			int32_t next = ( x + dx ) + ( y + dy ) * in.width;
			int32_t reached = search.cost [ top.cell ] + grids_step_cost ( in, x, y, dx, dy );

			if ( search.stamp [ next ] == search.now && reached >= search.cost [ next ] )
				continue;

			int32_t left = grids_estimate ( to.x - x - dx, to.y - y - dy );

			search.cost [ next ] = reached;
			search.parent [ next ] = top.cell;
			search.stamp [ next ] = search.now;
			search.closed [ next ] = 0;
			search.open.push ( grid_open { reached + left, left, next }, before );

		}

	}

	if ( !found )
		return false;

	cost = search.cost [ goal ];

	for ( int32_t at = goal; at != GRIDS_NONE; at = search.parent [ at ] ) {

		out.push ( grid_cell { at % in.width, at / in.width } );

		if ( out.count ( ) > total_cells )
			break;

	}

	for ( int32_t i = 0, j = out.count ( ) - 1; i < j; i++, j-- )
		stock::swap ( out [ i ], out [ j ] );

	return true;

}