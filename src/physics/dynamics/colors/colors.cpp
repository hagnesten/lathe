#include "physics/dynamics/colors/colors.h"
#include "physics/dynamics/bodies/bodies.h"
#include "stock/essentials/basics/basics.h"

void physics::colors_start ( coloring& into, int32_t motions ) {

	into.taken.fill ( motions, 0 );
	into.colors.clear ( );

}

void physics::colors_add ( coloring& into, int32_t a, int32_t b ) {

	uint64_t open = ~( into.taken [ a ] | into.taken [ b ] );
	int32_t color = open != 0 ? __builtin_ctzll ( open ) : COLORS_MOST;

	if ( color < COLORS_MOST ) {

		uint64_t bit = 1ull << color;

		if ( a != BODIES_FIXED )
			into.taken [ a ] |= bit;

		if ( b != BODIES_FIXED )
			into.taken [ b ] |= bit;

	}

	into.colors.push ( static_cast < uint8_t > ( color ) );

}

void physics::colors_finish ( coloring& of ) {

	int32_t used = 0;

	for ( uint8_t color : of.colors )
		used = stock::max ( used, color + 1 );

	of.starts.fill ( used + 1, 0 );
	of.order.resize ( of.colors.count ( ) );

	for ( uint8_t color : of.colors )
		of.starts [ color + 1 ]++;

	for ( int32_t c = 0; c < used; c++ )
		of.starts [ c + 1 ] += of.starts [ c ];

	for ( int32_t i = of.colors.count ( ) - 1; i >= 0; i-- )
		of.order [ --of.starts [ of.colors [ i ] + 1 ] ] = i;

	for ( int32_t c = 0; c < used; c++ )
		of.starts [ c ] = of.starts [ c + 1 ];

	of.starts [ used ] = of.colors.count ( );

}

int32_t physics::colors_count ( const coloring& of ) {

	return of.starts.count ( ) - 1;

}