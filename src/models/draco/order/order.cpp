#include "models/draco/order/order.h"
#include "stock/essentials/basics/basics.h"

void models::draco_order_make ( const draco_faces& made, const draco_table& table, int32_t way, draco_order& out ) {

	out.made = &made;
	out.table = &table;
	out.value_of.fill ( table.corner_of.count ( ), -1 );
	out.seen.fill ( made.faces, 0 );

	if ( way == DRACO_BY_DEGREE )
		out.degrees.fill ( table.corner_of.count ( ), 0 );

	for ( int32_t f = 0; f < made.faces; f++ )
		if ( way == DRACO_BY_DEGREE )
			out.degree ( f * 3 );
		else
			out.deep ( f * 3 );

}

bool models::draco_order::done ( int32_t corner ) const {

	return corner < 0 || seen [ corner / 3 ] != 0;

}

int32_t models::draco_order::right ( int32_t corner ) const {

	return made->across ( *table, draco_next ( corner ) );

}

int32_t models::draco_order::left ( int32_t corner ) const {

	return made->across ( *table, draco_previous ( corner ) );

}

bool models::draco_order::visit ( int32_t corner ) {

	int32_t& value = value_of [ table->vertex_of [ corner ] ];

	if ( value >= 0 )
		return false;

	value = corners.count ( );
	corners.push ( corner );

	return true;

}

bool models::draco_order::rim ( int32_t corner ) const {

	if ( !table->seams.empty ( ) )
		return table->seams [ made->base.vertex_of [ corner ] ] != 0;

	return made->open [ table->vertex_of [ corner ] ] != 0;

}

void models::draco_order::deep ( int32_t corner ) {

	stock::list < int32_t >& stack = stacks [ 0 ];

	if ( done ( corner ) )
		return;

	stack.push ( corner );
	visit ( draco_next ( corner ) );
	visit ( draco_previous ( corner ) );

	while ( !stack.empty ( ) ) {

		int32_t at = stack.back ( );

		stack.pop ( );

		if ( !done ( at ) )
			branch ( at );

	}

}

void models::draco_order::branch ( int32_t corner ) {

	while ( !done ( corner ) ) {

		seen [ corner / 3 ] = 1;

		if ( visit ( corner ) && !rim ( corner ) ) {

			corner = right ( corner );

			continue;

		}

		int32_t one = right ( corner );
		int32_t other = left ( corner );

		if ( !done ( one ) && !done ( other ) )
			stacks [ 0 ].push ( other );

		corner = done ( one ) ? other : one;

	}

}

int32_t models::draco_order::priority ( int32_t corner ) {

	int32_t vertex = table->vertex_of [ corner ];

	if ( value_of [ vertex ] >= 0 )
		return 0;

	return ++degrees [ vertex ] > 1 ? 1 : 2;

}

int32_t models::draco_order::pop ( ) {

	for ( int32_t p = best; p < DRACO_PRIORITIES; p++ ) {

		if ( stacks [ p ].empty ( ) )
			continue;

		int32_t corner = stacks [ p ].back ( );

		stacks [ p ].pop ( );
		best = p;

		return corner;

	}

	return -1;

}

void models::draco_order::degree ( int32_t corner ) {

	if ( done ( corner ) )
		return;

	best = 0;
	stacks [ 0 ].push ( corner );
	visit ( draco_next ( corner ) );
	visit ( draco_previous ( corner ) );
	visit ( corner );

	for ( int32_t at = pop ( ); at >= 0; at = pop ( ) ) {

		while ( !done ( at ) ) {

			seen [ at / 3 ] = 1;
			visit ( at );

			int32_t one = right ( at );
			int32_t other = left ( at );
			bool closed = done ( one );
			int32_t next = -1;

			if ( !done ( other ) ) {

				int32_t rank = priority ( other );

				if ( closed && rank <= best ) {

					next = other;

				} else {

					stacks [ rank ].push ( other );
					best = stock::min ( best, rank );

				}

			}

			if ( !closed ) {

				int32_t rank = priority ( one );

				if ( rank <= best ) {

					next = one;

				} else {

					stacks [ rank ].push ( one );
					best = stock::min ( best, rank );

				}

			}

			at = next;

		}

	}

}