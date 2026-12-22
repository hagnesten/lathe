#include "video/motion/motion.h"
#include "stock/math/scalar/scalar.h"

constinit const uint8_t video::motion_odds [ 2 ] [ MOTION_ODDS ] = {
	{ 162, 128, 225, 146, 172, 147, 214, 39, 156, 128, 129, 132, 75, 145, 178, 206, 239, 254, 254 },
	{ 164, 128, 204, 170, 119, 235, 140, 230, 228, 128, 130, 130, 74, 148, 180, 203, 236, 254, 254 }
};

constinit const uint8_t video::motion_update_odds [ 2 ] [ MOTION_ODDS ] = {
	{ 237, 246, 253, 253, 254, 254, 254, 254, 254, 254, 254, 254, 254, 254, 250, 250, 252, 254, 254 },
	{ 231, 243, 245, 253, 254, 254, 254, 254, 254, 254, 254, 254, 254, 254, 251, 251, 254, 254, 254 }
};

constinit const uint8_t video::motion_way_odds [ 6 ] [ MOTION_WAYS ] = { { 7, 1, 1, 143 }, { 14, 18, 14, 107 }, { 135, 64, 57, 68 }, { 60, 56, 128, 65 }, { 159, 134, 128, 34 }, { 234, 188, 128, 28 } };

constinit const int16_t video::motion_taps [ MOTION_WHOLE ] [ MOTION_TAPS ] = { { 0, 0, 128, 0, 0, 0 }, { 0, -6, 123, 12, -1, 0 }, { 2, -11, 108, 36, -8, 1 }, { 0, -9, 93, 50, -6, 0 }, { 3, -16, 77, 77, -16, 3 }, { 0, -6, 50, 93, -9, 0 }, { 1, -8, 36, 108, -11, 2 }, { 0, -1, 12, 123, -6, 0 } };

bool video::motion::operator == ( const motion& other ) const {

	return row == other.row && column == other.column;

}

video::motion video::motion_limits::hold ( motion from ) const {

	return { static_cast < int16_t > ( stock::clamp ( static_cast < int32_t > ( from.row ), top, bottom ) ), static_cast < int16_t > ( stock::clamp ( static_cast < int32_t > ( from.column ), left, right ) ) };

}

bool video::motion_limits::holds ( motion one ) const {

	return hold ( one ) == one;

}

video::motion_limits video::motion_bounds ( int32_t x, int32_t y, int32_t across, int32_t down ) {

	return { -( y + 1 ) * MOTION_PAST, ( down - y ) * MOTION_PAST, -( x + 1 ) * MOTION_PAST, ( across - x ) * MOTION_PAST };

}

video::motion_guesses video::motion_guess ( const moved_square* squares, int32_t x, int32_t y, int32_t across, const motion_limits& limits ) {

	const moved_square outside;
	const moved_square* here = squares + static_cast < int64_t > ( y ) * across + x;
	const moved_square* beside [ 3 ] = { y > 0 ? here - across : &outside, x > 0 ? here - 1 : &outside, x > 0 && y > 0 ? here - across - 1 : &outside };
	motion found [ MOTION_WAYS ];
	int32_t counts [ MOTION_WAYS ] = { };
	int32_t last = 0;
	motion_guesses made;

	for ( int32_t i = 0; i < 3; i++ ) {

		const moved_square& one = *beside [ i ];
		int32_t weight = i < 2 ? 2 : 1;

		if ( !one.moved )
			continue;

		if ( one.by == motion ( ) ) {

			counts [ 0 ] += weight;

			continue;

		}

		if ( last == 0 || !( one.by == found [ last ] ) )
			found [ ++last ] = one.by;

		counts [ last ] += weight;

	}

	if ( counts [ 3 ] > 0 && found [ 3 ] == found [ 1 ] )
		counts [ 1 ]++;

	counts [ 3 ] = 0;

	if ( counts [ 2 ] > counts [ 1 ] ) {

		stock::swap ( counts [ 1 ], counts [ 2 ] );
		stock::swap ( found [ 1 ], found [ 2 ] );

	}

	made.nearest = limits.hold ( found [ 1 ] );
	made.near = limits.hold ( found [ 2 ] );
	made.best = counts [ 1 ] >= counts [ 0 ] ? made.nearest : motion ( );

	for ( int32_t i = 0; i < MOTION_WAYS; i++ )
		made.odds [ i ] = motion_way_odds [ counts [ i ] ] [ i ];

	return made;

}

int32_t video::motion_way_cost ( const coin_costs& costs, const motion_guesses& guesses, motion_way way ) {

	int32_t steps = static_cast < int32_t > ( way );
	int32_t sum = costs.put ( false, guesses.odds [ steps ] );

	for ( int32_t i = 0; i < steps; i++ )
		sum += costs.put ( true, guesses.odds [ i ] );

	return sum;

}

void video::motion_way_write ( const motion_guesses& guesses, motion_way way, coin_writer& out ) {

	int32_t steps = static_cast < int32_t > ( way );

	for ( int32_t i = 0; i < steps; i++ )
		out.put ( true, guesses.odds [ i ] );

	out.put ( false, guesses.odds [ steps ] );

}

void video::motion_change_write ( motion from, motion to, coin_writer& out ) {

	auto coin = [ & ] ( bool set, int32_t odds ) { out.put ( set, odds ); };

	motion_part_walk ( 0, to.row - from.row, coin );
	motion_part_walk ( 1, to.column - from.column, coin );

}

void video::motion_costs::begin ( const coin_costs& costs ) {

	for ( int32_t part = 0; part < 2; part++ )
		for ( int32_t size = 0; size < MOTION_SIZES; size++ )
			motion_part_walk ( part, size * 2, [ & ] ( bool set, int32_t odds ) { of [ part ] [ size ] += costs.put ( set, odds ); } );

}

int32_t video::motion_costs::change ( motion from, motion to ) const {

	return of [ 0 ] [ stock::min ( stock::abs ( to.row - from.row ) / 2, MOTION_SIZES - 1 ) ] + of [ 1 ] [ stock::min ( stock::abs ( to.column - from.column ) / 2, MOTION_SIZES - 1 ) ];

}

int32_t video::motion_apart ( const uint8_t* a, int32_t a_stride, const uint8_t* b, int32_t b_stride, int32_t side ) {

	int32_t sum = 0;

	for ( int32_t y = 0; y < side; y++, a += a_stride, b += b_stride )
		for ( int32_t x = 0; x < side; x++ )
			sum += stock::abs ( a [ x ] - b [ x ] );

	return sum;

}

void video::motion_draw ( const plane& from, int32_t x, int32_t y, int32_t side, motion by, uint8_t* to, int32_t stride ) {

	const uint8_t* at = from.place ( x + ( by.column >> 3 ), y + ( by.row >> 3 ) );
	const int16_t* wide = motion_taps [ by.column & 7 ];
	const int16_t* high = motion_taps [ by.row & 7 ];
	uint8_t held [ ( 16 + MOTION_TAPS - 1 ) * 16 ];

	for ( int32_t r = 0; r < side + MOTION_TAPS - 1; r++ ) {

		const uint8_t* row = at + ( r - 2 ) * from.stride;

		for ( int32_t i = 0; i < side; i++ )
			held [ r * 16 + i ] = static_cast < uint8_t > ( stock::clamp ( ( row [ i - 2 ] * wide [ 0 ] + row [ i - 1 ] * wide [ 1 ] + row [ i ] * wide [ 2 ] + row [ i + 1 ] * wide [ 3 ] + row [ i + 2 ] * wide [ 4 ] + row [ i + 3 ] * wide [ 5 ] + 64 ) >> 7, 0, 255 ) );

	}

	for ( int32_t r = 0; r < side; r++ ) {

		const uint8_t* row = held + r * 16;

		for ( int32_t i = 0; i < side; i++ )
			to [ r * stride + i ] = static_cast < uint8_t > ( stock::clamp ( ( row [ i ] * high [ 0 ] + row [ i + 16 ] * high [ 1 ] + row [ i + 32 ] * high [ 2 ] + row [ i + 48 ] * high [ 3 ] + row [ i + 64 ] * high [ 4 ] + row [ i + 80 ] * high [ 5 ] + 64 ) >> 7, 0, 255 ) );

	}

}

int64_t video::motion_search::score ( motion one ) const {

	int32_t apart = 0;

	if ( ( ( one.row | one.column ) & 7 ) == 0 ) {

		apart = motion_apart ( wanted, stride, before->place ( x + ( one.column >> 3 ), y + ( one.row >> 3 ) ), before->stride, 16 );

	} else {

		uint8_t drawn [ 256 ];

		motion_draw ( *before, x, y, 16, one, drawn, 16 );
		apart = motion_apart ( wanted, stride, drawn, 16, 16 );

	}

	return static_cast < int64_t > ( apart ) * 256 + static_cast < int64_t > ( bit ) * costs->change ( guesses->best, one );

}

video::motion video::motion_search::find ( const motion* starts, int32_t count ) const {

	motion best;
	int64_t least = score ( best );

	auto look = [ & ] ( motion one ) {

		if ( !limits.holds ( one ) || one == best )
			return false;

		int64_t got = score ( one );

		if ( got >= least )
			return false;

		least = got;
		best = one;

		return true;

	};

	for ( int32_t i = 0; i < count; i++ )
		look ( { static_cast < int16_t > ( ( starts [ i ].row + 4 ) & ~7 ), static_cast < int16_t > ( ( starts [ i ].column + 4 ) & ~7 ) } );

	for ( int32_t step = MOTION_STRIDE_FIRST * MOTION_WHOLE; step >= 2; step /= 2 ) {

		bool moved = true;

		while ( moved ) {

			motion center = best;

			moved = false;

			for ( int32_t i = 0; i < 9; i++ )
				if ( i != 4 && ( step < MOTION_WHOLE || i % 2 == 1 ) )
					moved = look ( { static_cast < int16_t > ( center.row + ( i / 3 - 1 ) * step ), static_cast < int16_t > ( center.column + ( i % 3 - 1 ) * step ) } ) || moved;

			moved = moved && step >= MOTION_WHOLE;

		}

	}

	return best;

}