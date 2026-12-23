#include "graphics/hulls/hulls.h"
#include "stock/math/scalar/scalar.h"

void graphics::hulls_mark ( hull_shelf& shelf, const uint8_t* rgba, int32_t width, int32_t height ) {

	int64_t count = static_cast < int64_t > ( width ) * height;
	bool clear = false;

	shelf = hull_shelf ( );

	if ( !rgba || width < HULLS_LEAST || height < HULLS_LEAST )
		return;

	for ( int64_t i = 0; !clear && i < count; i++ )
		clear = rgba [ i * 4 + 3 ] == 0;

	if ( !clear )
		return;

	shelf.width = width;
	shelf.height = height;
	shelf.seen.resize ( static_cast < int32_t > ( ( count + 31 ) / 32 ) );

	for ( uint32_t& word : shelf.seen )
		word = 0;

	for ( int64_t i = 0; i < count; i++ )
		if ( rgba [ i * 4 + 3 ] != 0 )
			shelf.seen [ static_cast < int32_t > ( i / 32 ) ] |= 1u << ( i % 32 );

}

bool graphics::hulls_seen ( const hull_shelf& shelf, int32_t x, int32_t y ) {

	int64_t at = static_cast < int64_t > ( y ) * shelf.width + x;

	return ( shelf.seen [ static_cast < int32_t > ( at / 32 ) ] >> ( at % 32 ) & 1u ) != 0;

}

bool graphics::hulls_row ( const hull_shelf& shelf, int32_t y, int32_t left, int32_t right, int32_t& first, int32_t& last ) {

	first = left;
	last = right - 1;

	while ( first <= last && !hulls_seen ( shelf, first, y ) )
		first++;

	while ( last > first && !hulls_seen ( shelf, last, y ) )
		last--;

	return first <= last;

}

void graphics::hulls_take ( hull_bounds& bounds, int32_t left, int32_t top, int32_t right, int32_t bottom ) {

	bounds.low_x = stock::min ( bounds.low_x, left );
	bounds.low_y = stock::min ( bounds.low_y, top );
	bounds.high_x = stock::max ( bounds.high_x, right );
	bounds.high_y = stock::max ( bounds.high_y, bottom );
	bounds.low_sum = stock::min ( bounds.low_sum, left + top );
	bounds.high_sum = stock::max ( bounds.high_sum, right + bottom );
	bounds.low_difference = stock::min ( bounds.low_difference, left - bottom );
	bounds.high_difference = stock::max ( bounds.high_difference, right - top );

}

void graphics::hulls_shape ( const hull_bounds& bounds, bool flip_x, bool flip_y, sprite_hull& out ) {

	int32_t top_left = bounds.low_sum - bounds.low_x - bounds.low_y;
	int32_t top_right = bounds.high_x - bounds.low_y - bounds.high_difference;
	int32_t bottom_right = bounds.high_x + bounds.high_y - bounds.high_sum;
	int32_t bottom_left = bounds.low_difference - bounds.low_x + bounds.high_y;
	int32_t area = ( bounds.high_x - bounds.low_x ) * ( bounds.high_y - bounds.low_y );
	int32_t lost = ( top_left * top_left + top_right * top_right + bottom_right * bottom_right + bottom_left * bottom_left ) / 2;

	out.cut = static_cast < float > ( area - lost ) < static_cast < float > ( area ) * HULLS_WORTH;

	const int32_t cut [ 16 ] = {

		bounds.low_x + top_left, bounds.low_y,
		bounds.high_x - top_right, bounds.low_y,
		bounds.low_x, bounds.low_y + top_left,
		bounds.high_x, bounds.low_y + top_right,
		bounds.low_x, bounds.high_y - bottom_left,
		bounds.high_x, bounds.high_y - bottom_right,
		bounds.low_x + bottom_left, bounds.high_y,
		bounds.high_x - bottom_right, bounds.high_y

	};

	const int32_t box [ 8 ] = { bounds.low_x, bounds.low_y, bounds.high_x, bounds.low_y, bounds.low_x, bounds.high_y, bounds.high_x, bounds.high_y };

	for ( int32_t i = 0; i < HULLS_BYTES; i++ ) {

		int32_t value = out.cut ? cut [ i ] : box [ i < 8 ? i : 6 + i % 2 ];

		out.corners [ i ] = static_cast < uint8_t > ( ( i % 2 == 0 ? flip_x : flip_y ) ? HULLS_REACH - value : value );

	}

}

void graphics::hulls_fit ( const hull_shelf& shelf, const uint16_t* low, const uint16_t* high, sprite_hull& out ) {

	const int32_t sides [ 2 ] = { shelf.width, shelf.height };
	double start [ 2 ] = { };
	double span [ 2 ] = { };
	int32_t from [ 2 ] = { };
	int32_t to [ 2 ] = { };
	hull_bounds bounds;
	bool any = false;

	out = sprite_hull ( );

	for ( int32_t i = 0; i < 2; i++ ) {

		start [ i ] = stock::min ( low [ i ], high [ i ] ) / 65535.0 * sides [ i ];
		span [ i ] = stock::max ( low [ i ], high [ i ] ) / 65535.0 * sides [ i ] - start [ i ];

		if ( span [ i ] < HULLS_LEAST )
			return;

		from [ i ] = stock::max ( static_cast < int32_t > ( start [ i ] + 0.5 ), 0 );
		to [ i ] = stock::min ( static_cast < int32_t > ( start [ i ] + span [ i ] + 0.5 ), sides [ i ] );

	}

	auto placed = [ & ] ( int32_t texel, int32_t axis, bool up ) {

		double at = ( texel - start [ axis ] ) / span [ axis ] * HULLS_REACH;
		int32_t whole = static_cast < int32_t > ( stock::clamp ( at, 0.0, static_cast < double > ( HULLS_REACH ) ) );

		return up && whole < at && whole < HULLS_REACH ? whole + 1 : whole;

	};

	for ( int32_t y = from [ 1 ]; y < to [ 1 ]; y++ ) {

		int32_t first = 0;
		int32_t last = 0;

		if ( !hulls_row ( shelf, y, from [ 0 ], to [ 0 ], first, last ) )
			continue;

		hulls_take ( bounds, placed ( first - 1, 0, false ), placed ( y - 1, 1, false ), placed ( last + 2, 0, true ), placed ( y + 2, 1, true ) );
		any = true;

	}

	if ( any ) {

		hulls_shape ( bounds, low [ 0 ] > high [ 0 ], low [ 1 ] > high [ 1 ], out );

		return;

	}

	for ( uint8_t& corner : out.corners )
		corner = 0;

}

graphics::sprite_hull graphics::hulls_find ( hull_shelf& shelf, const uint16_t* low, const uint16_t* high ) {

	if ( shelf.seen.empty ( ) )
		return sprite_hull ( );

	uint64_t key = static_cast < uint64_t > ( low [ 0 ] ) | static_cast < uint64_t > ( low [ 1 ] ) << 16 | static_cast < uint64_t > ( high [ 0 ] ) << 32 | static_cast < uint64_t > ( high [ 1 ] ) << 48;

	if ( const int32_t* found = shelf.places.find ( key ) )
		return shelf.made [ *found ];

	if ( shelf.made.count ( ) >= HULLS_MOST )
		return sprite_hull ( );

	sprite_hull made;

	hulls_fit ( shelf, low, high, made );
	shelf.places.set ( key, shelf.made.count ( ) );
	shelf.made.push ( made );
	shelf.cut = shelf.cut || made.cut;

	return made;

}