#include "films/avc/guessing/guessing.h"
#include "stock/essentials/basics/basics.h"

int32_t* films::avc_edges::middle ( ) {

	return line + 8;

}

void films::avc_edges_take ( avc_edges& to, const uint16_t* at, int32_t stride, int32_t side, const avc_sides& open ) {

	int32_t* m = to.middle ( );
	const uint16_t* above = at - stride;

	if ( open.corner )
		m [ 0 ] = above [ -1 ];

	if ( open.left )
		for ( int32_t y = 0; y < side; y++ )
			m [ -1 - y ] = at [ y * stride - 1 ];

	if ( !open.above )
		return;

	for ( int32_t x = 0; x < side; x++ )
		m [ 1 + x ] = above [ x ];

	for ( int32_t x = side; x < side * 2; x++ )
		m [ 1 + x ] = above [ open.right ? x : side - 1 ];

}

int32_t films::avc_three ( const int32_t* at, int32_t step ) {

	return ( at [ 0 ] + 2 * at [ step ] + at [ step * 2 ] + 2 ) >> 2;

}

void films::avc_edges_soften ( avc_edges& in, const avc_sides& open ) {

	avc_edges from = in;
	const int32_t* f = from.middle ( );
	int32_t* m = in.middle ( );

	if ( open.above ) {

		m [ 1 ] = open.corner ? avc_three ( f, 1 ) : ( 3 * f [ 1 ] + f [ 2 ] + 2 ) >> 2;

		for ( int32_t x = 1; x < 15; x++ )
			m [ 1 + x ] = avc_three ( f + x, 1 );

		m [ 16 ] = ( f [ 15 ] + 3 * f [ 16 ] + 2 ) >> 2;

	}

	if ( open.corner ) {

		if ( open.above && open.left )
			m [ 0 ] = avc_three ( f - 1, 1 );
		else if ( open.above || open.left )
			m [ 0 ] = ( 3 * f [ 0 ] + f [ open.above ? 1 : -1 ] + 2 ) >> 2;

	}

	if ( open.left ) {

		m [ -1 ] = open.corner ? avc_three ( f, -1 ) : ( 3 * f [ -1 ] + f [ -2 ] + 2 ) >> 2;

		for ( int32_t y = 1; y < 7; y++ )
			m [ -1 - y ] = avc_three ( f - y, -1 );

		m [ -8 ] = ( f [ -7 ] + 3 * f [ -8 ] + 2 ) >> 2;

	}

}

int32_t films::avc_guess_slanted ( const int32_t* m, int32_t side, int32_t mode, int32_t x, int32_t y ) {

	const int32_t* above = m + 1;

	if ( mode == 3 )
		return x + y == side * 2 - 2 ? ( above [ side * 2 - 2 ] + 3 * above [ side * 2 - 1 ] + 2 ) >> 2 : avc_three ( above + x + y, 1 );

	if ( mode == 4 )
		return avc_three ( m + x - y - 1, 1 );

	if ( mode == 5 ) {

		int32_t z = 2 * x - y;
		int32_t i = x - ( y >> 1 );

		if ( z < 0 )
			return avc_three ( m + z, 1 );

		return z & 1 ? avc_three ( m + i - 1, 1 ) : ( m [ i ] + m [ i + 1 ] + 1 ) >> 1;

	}

	if ( mode == 6 ) {

		int32_t z = 2 * y - x;
		int32_t i = y - ( x >> 1 );

		if ( z < 0 )
			return avc_three ( m - z, -1 );

		return z & 1 ? avc_three ( m - i + 1, -1 ) : ( m [ -i ] + m [ -i - 1 ] + 1 ) >> 1;

	}

	if ( mode == 7 ) {

		int32_t i = x + ( y >> 1 );

		return y & 1 ? avc_three ( above + i, 1 ) : ( above [ i ] + above [ i + 1 ] + 1 ) >> 1;

	}

	int32_t z = x + 2 * y;
	int32_t i = y + ( x >> 1 );

	if ( z > side * 2 - 3 )
		return m [ -side ];

	if ( z == side * 2 - 3 )
		return ( m [ -side + 1 ] + 3 * m [ -side ] + 2 ) >> 2;

	return z & 1 ? avc_three ( m - 1 - i, -1 ) : ( m [ -1 - i ] + m [ -2 - i ] + 1 ) >> 1;

}

void films::avc_guess_block ( uint16_t* to, int32_t stride, int32_t side, int32_t mode, avc_edges& in, const avc_sides& open, int32_t half ) {

	const int32_t* m = in.middle ( );

	if ( mode == 2 ) {

		int32_t total = 0;
		int32_t sides = ( open.left ? 1 : 0 ) + ( open.above ? 1 : 0 );

		for ( int32_t i = 1; i <= side; i++ )
			total += ( open.left ? m [ -i ] : 0 ) + ( open.above ? m [ i ] : 0 );

		avc_guess_flat ( to, stride, side, side, sides == 0 ? half : ( total + side * sides / 2 ) / ( side * sides ) );

		return;

	}

	for ( int32_t y = 0; y < side; y++ )
		for ( int32_t x = 0; x < side; x++ )
			to [ y * stride + x ] = static_cast < uint16_t > ( mode == 0 ? m [ 1 + x ] : mode == 1 ? m [ -1 - y ] : avc_guess_slanted ( m, side, mode, x, y ) );

}

void films::avc_guess_flat ( uint16_t* to, int32_t stride, int32_t wide, int32_t high, int32_t value ) {

	for ( int32_t y = 0; y < high; y++ )
		for ( int32_t x = 0; x < wide; x++ )
			to [ y * stride + x ] = static_cast < uint16_t > ( value );

}

void films::avc_guess_copied ( uint16_t* to, int32_t stride, int32_t wide, int32_t high, bool down ) {

	for ( int32_t y = 0; y < high; y++ )
		for ( int32_t x = 0; x < wide; x++ )
			to [ y * stride + x ] = down ? to [ x - stride ] : to [ y * stride - 1 ];

}

void films::avc_guess_sloped ( uint16_t* to, int32_t stride, int32_t wide, int32_t high, int32_t most ) {

	const uint16_t* above = to - stride;
	int32_t half_wide = wide >> 1;
	int32_t half_high = high >> 1;
	int32_t across = 0;
	int32_t down = 0;

	for ( int32_t i = 1; i <= half_wide; i++ )
		across += i * ( above [ half_wide - 1 + i ] - above [ half_wide - 1 - i ] );

	for ( int32_t i = 1; i <= half_high; i++ )
		down += i * ( to [ ( half_high - 1 + i ) * stride - 1 ] - to [ ( half_high - 1 - i ) * stride - 1 ] );

	int32_t start = 16 * ( to [ ( high - 1 ) * stride - 1 ] + above [ wide - 1 ] );
	int32_t right = wide == 16 ? ( 5 * across + 32 ) >> 6 : ( 34 * across + 32 ) >> 6;
	int32_t under = high == 16 ? ( 5 * down + 32 ) >> 6 : ( 34 * down + 32 ) >> 6;

	for ( int32_t y = 0; y < high; y++ )
		for ( int32_t x = 0; x < wide; x++ )
			to [ y * stride + x ] = static_cast < uint16_t > ( stock::clamp ( ( start + right * ( x - half_wide + 1 ) + under * ( y - half_high + 1 ) + 16 ) >> 5, 0, most ) );

}

int32_t films::avc_sum_left ( const uint16_t* at, int32_t stride, int32_t count ) {

	int32_t total = 0;

	for ( int32_t y = 0; y < count; y++ )
		total += at [ y * stride - 1 ];

	return total;

}

int32_t films::avc_sum_above ( const uint16_t* at, int32_t stride, int32_t count ) {

	int32_t total = 0;

	for ( int32_t x = 0; x < count; x++ )
		total += at [ x - stride ];

	return total;

}