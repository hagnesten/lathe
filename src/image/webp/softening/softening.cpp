#include "image/webp/softening/softening.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

void image::webp_soften ( webp_frame& frame ) {

	for ( int32_t i = 0; i < frame.squares.count ( ); i++ ) {

		const webp_square& square = frame.squares [ i ];
		webp_limits limits = webp_limits_of ( frame, square );
		int32_t x = i % frame.across;
		int32_t y = i / frame.across;
		bool inside = square.split || !square.empty;

		if ( limits.outer == 0 )
			continue;

		webp_soften_edges ( frame.planes [ 0 ], x, y, 16, limits, frame.simple, inside );

		if ( frame.simple )
			continue;

		webp_soften_edges ( frame.planes [ 1 ], x, y, 8, limits, false, inside );
		webp_soften_edges ( frame.planes [ 2 ], x, y, 8, limits, false, inside );

	}

}

image::webp_limits image::webp_limits_of ( const webp_frame& frame, const webp_square& square ) {

	int32_t level = frame.level;

	if ( frame.level == 0 )
		return webp_limits ( );

	if ( frame.segmented )
		level = stock::clamp ( frame.segments [ square.segment ].level + ( frame.segment_exact ? 0 : level ), 0, 63 );

	return webp_limits_at ( stock::clamp ( level + frame.level_change + ( square.split ? frame.split_change : 0 ), 0, 63 ), frame.sharpness );

}

image::webp_limits image::webp_limits_at ( int32_t level, int32_t sharpness ) {

	webp_limits made;

	if ( level == 0 )
		return made;

	made.beside = level;

	if ( sharpness > 0 )
		made.beside = stock::min ( level >> ( sharpness > 4 ? 2 : 1 ), 9 - sharpness );

	made.beside = stock::max ( made.beside, 1 );
	made.outer = ( level + 2 ) * 2 + made.beside;
	made.inner = level * 2 + made.beside;
	made.busy = level >= 40 ? 2 : level >= 15 ? 1 : 0;

	return made;

}

void image::webp_soften_edges ( webp_plane& plane, int32_t x, int32_t y, int32_t side, const webp_limits& limits, bool simple, bool inside ) {

	uint8_t* at = plane.place ( x * side, y * side );

	if ( x > 0 )
		webp_soften_line ( at, 1, plane.stride, side, limits.outer, limits, simple, true );

	for ( int32_t i = 4; inside && i < side; i += 4 )
		webp_soften_line ( at + i, 1, plane.stride, side, limits.inner, limits, simple, false );

	if ( y > 0 )
		webp_soften_line ( at, plane.stride, 1, side, limits.outer, limits, simple, true );

	for ( int32_t i = 4; inside && i < side; i += 4 )
		webp_soften_line ( at + i * plane.stride, plane.stride, 1, side, limits.inner, limits, simple, false );

}

void image::webp_soften_line ( uint8_t* at, int32_t across, int32_t along, int32_t count, int32_t limit, const webp_limits& limits, bool simple, bool square_edge ) {

	for ( int32_t i = 0; i < count; i++, at += along ) {

		if ( !webp_line_smooth ( at, across, limit, limits, simple ) )
			continue;

		bool busy = stock::abs ( at [ -2 * across ] - at [ -across ] ) > limits.busy || stock::abs ( at [ across ] - at [ 0 ] ) > limits.busy;

		if ( simple || ( square_edge && busy ) ) {

			webp_pull ( at, across, true );

		} else if ( square_edge ) {

			int32_t pull = webp_held ( webp_held ( webp_signed ( at [ -2 * across ] ) - webp_signed ( at [ across ] ) ) + 3 * ( webp_signed ( at [ 0 ] ) - webp_signed ( at [ -across ] ) ) );

			webp_shift_pair ( at [ -across ], at [ 0 ], ( 27 * pull + 63 ) >> 7 );
			webp_shift_pair ( at [ -2 * across ], at [ across ], ( 18 * pull + 63 ) >> 7 );
			webp_shift_pair ( at [ -3 * across ], at [ 2 * across ], ( 9 * pull + 63 ) >> 7 );

		} else {

			int32_t pull = webp_pull ( at, across, busy );

			if ( !busy )
				webp_shift_pair ( at [ -2 * across ], at [ across ], ( pull + 1 ) >> 1 );

		}

	}

}

bool image::webp_line_smooth ( const uint8_t* at, int32_t across, int32_t limit, const webp_limits& limits, bool simple ) {

	if ( stock::abs ( at [ -across ] - at [ 0 ] ) * 2 + stock::abs ( at [ -2 * across ] - at [ across ] ) / 2 > limit )
		return false;

	for ( int32_t i = -4; !simple && i < 3; i++ )
		if ( i != -1 && stock::abs ( at [ i * across ] - at [ ( i + 1 ) * across ] ) > limits.beside )
			return false;

	return true;

}

int32_t image::webp_pull ( uint8_t* at, int32_t across, bool wide ) {

	int32_t before = webp_signed ( at [ -across ] );
	int32_t after = webp_signed ( at [ 0 ] );
	int32_t pull = webp_held ( ( wide ? webp_held ( webp_signed ( at [ -2 * across ] ) - webp_signed ( at [ across ] ) ) : 0 ) + 3 * ( after - before ) );
	int32_t moved = webp_held ( pull + 4 ) >> 3;

	at [ 0 ] = static_cast < uint8_t > ( webp_held ( after - moved ) + 128 );
	at [ -across ] = static_cast < uint8_t > ( webp_held ( before + ( webp_held ( pull + 3 ) >> 3 ) ) + 128 );

	return moved;

}

void image::webp_shift_pair ( uint8_t& before, uint8_t& after, int32_t amount ) {

	int32_t held = webp_held ( amount );

	before = static_cast < uint8_t > ( webp_held ( webp_signed ( before ) + held ) + 128 );
	after = static_cast < uint8_t > ( webp_held ( webp_signed ( after ) - held ) + 128 );

}

int32_t image::webp_signed ( uint8_t value ) {

	return value - 128;

}

int32_t image::webp_held ( int32_t value ) {

	return stock::clamp ( value, -128, 127 );

}