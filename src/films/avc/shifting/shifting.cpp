#include "films/avc/shifting/shifting.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

const uint16_t* films::avc_sheet_part ( const avc_sheet& from, int32_t x, int32_t y, int32_t wide, int32_t high, uint16_t* room, int32_t& stride ) {

	if ( x >= 0 && y >= 0 && x + wide <= from.wide && y + high <= from.high ) {

		stride = from.stride;

		return from.at + static_cast < int64_t > ( y ) * from.stride + x;

	}

	stride = AVC_SHIFT_SIDE;

	for ( int32_t row = 0; row < high; row++ ) {

		const uint16_t* line = from.at + static_cast < int64_t > ( stock::clamp ( y + row, 0, from.high - 1 ) ) * from.stride;

		for ( int32_t column = 0; column < wide; column++ )
			room [ row * AVC_SHIFT_SIDE + column ] = line [ stock::clamp ( x + column, 0, from.wide - 1 ) ];

	}

	return room;

}

void films::avc_shift_line ( const uint16_t* from, int32_t stride, int32_t step, int32_t wide, int32_t high, int32_t most, uint16_t* out ) {

	for ( int32_t y = 0; y < high; y++ ) {

		const uint16_t* in = from + y * stride;

		for ( int32_t x = 0; x < wide; x++ ) {

			int32_t made = in [ x - 2 * step ] + in [ x + 3 * step ] - 5 * ( in [ x - step ] + in [ x + 2 * step ] ) + 20 * ( in [ x ] + in [ x + step ] );

			out [ y * 16 + x ] = static_cast < uint16_t > ( stock::clamp ( ( made + 16 ) >> 5, 0, most ) );

		}

	}

}

void films::avc_shift_center ( const uint16_t* from, int32_t stride, int32_t wide, int32_t high, int32_t most, uint16_t* out ) {

	int32_t room [ AVC_SHIFT_SIDE * 16 ];

	for ( int32_t y = 0; y < high + 5; y++ ) {

		const uint16_t* in = from + ( y - 2 ) * stride;

		for ( int32_t x = 0; x < wide; x++ )
			room [ y * 16 + x ] = in [ x - 2 ] + in [ x + 3 ] - 5 * ( in [ x - 1 ] + in [ x + 2 ] ) + 20 * ( in [ x ] + in [ x + 1 ] );

	}

	for ( int32_t y = 0; y < high; y++ ) {

		const int32_t* in = room + y * 16;

		for ( int32_t x = 0; x < wide; x++ ) {

			int32_t made = in [ x ] + in [ x + 80 ] - 5 * ( in [ x + 16 ] + in [ x + 64 ] ) + 20 * ( in [ x + 32 ] + in [ x + 48 ] );

			out [ y * 16 + x ] = static_cast < uint16_t > ( stock::clamp ( ( made + 512 ) >> 10, 0, most ) );

		}

	}

}

void films::avc_shift_average ( uint16_t* to, const uint16_t* with, int32_t stride, int32_t wide, int32_t high ) {

	for ( int32_t y = 0; y < high; y++ )
		for ( int32_t x = 0; x < wide; x++ )
			to [ y * 16 + x ] = static_cast < uint16_t > ( ( to [ y * 16 + x ] + with [ y * stride + x ] + 1 ) >> 1 );

}

void films::avc_shift_luma ( const avc_sheet& from, int32_t x, int32_t y, int32_t wide, int32_t high, int32_t most, uint16_t* out ) {

	uint16_t room [ AVC_SHIFT_SIDE * AVC_SHIFT_SIDE ];
	uint16_t other [ 256 ];
	int32_t stride = 0;
	int32_t across = x & 3;
	int32_t down = y & 3;
	const uint16_t* in = avc_sheet_part ( from, ( x >> 2 ) - 2, ( y >> 2 ) - 2, wide + 5, high + 5, room, stride ) + 2 * stride + 2;
	int32_t right = across == 3 ? 1 : 0;
	int32_t under = down == 3 ? stride : 0;

	if ( across == 0 && down == 0 ) {

		for ( int32_t row = 0; row < high; row++ )
			stock::bytes_copy ( out + row * 16, in + row * stride, wide * 2 );

		return;

	}

	if ( down == 0 ) {

		avc_shift_line ( in, stride, 1, wide, high, most, out );

		if ( across != 2 )
			avc_shift_average ( out, in + right, stride, wide, high );

		return;

	}

	if ( across == 0 ) {

		avc_shift_line ( in, stride, stride, wide, high, most, out );

		if ( down != 2 )
			avc_shift_average ( out, in + under, stride, wide, high );

		return;

	}

	if ( across == 2 || down == 2 )
		avc_shift_center ( in, stride, wide, high, most, out );
	else
		avc_shift_line ( in + under, stride, 1, wide, high, most, out );

	if ( across == 2 && down == 2 )
		return;

	if ( across == 2 )
		avc_shift_line ( in + under, stride, 1, wide, high, most, other );
	else
		avc_shift_line ( in + right, stride, stride, wide, high, most, other );

	avc_shift_average ( out, other, 16, wide, high );

}

void films::avc_shift_chroma ( const avc_sheet& from, int32_t x, int32_t y, int32_t across, int32_t down, int32_t wide, int32_t high, uint16_t* out ) {

	uint16_t room [ AVC_SHIFT_SIDE * AVC_SHIFT_SIDE ];
	int32_t stride = 0;
	const uint16_t* in = avc_sheet_part ( from, x, y, wide + 1, high + 1, room, stride );
	int32_t a = ( 8 - across ) * ( 8 - down );
	int32_t b = across * ( 8 - down );
	int32_t c = ( 8 - across ) * down;
	int32_t d = across * down;

	for ( int32_t row = 0; row < high; row++ ) {

		const uint16_t* one = in + row * stride;
		const uint16_t* two = one + stride;

		for ( int32_t column = 0; column < wide; column++ )
			out [ row * 16 + column ] = static_cast < uint16_t > ( ( a * one [ column ] + b * one [ column + 1 ] + c * two [ column ] + d * two [ column + 1 ] + 32 ) >> 6 );

	}

}

void films::avc_blend_one ( uint16_t* to, int32_t stride, const uint16_t* from, int32_t wide, int32_t high, const avc_blend& with, int32_t list, int32_t most ) {

	if ( !with.weighted ) {

		for ( int32_t y = 0; y < high; y++ )
			stock::bytes_copy ( to + y * stride, from + y * 16, wide * 2 );

		return;

	}

	int32_t round = with.bits > 0 ? 1 << ( with.bits - 1 ) : 0;

	for ( int32_t y = 0; y < high; y++ )
		for ( int32_t x = 0; x < wide; x++ )
			to [ y * stride + x ] = static_cast < uint16_t > ( stock::clamp ( ( ( from [ y * 16 + x ] * with.weights [ list ] + round ) >> with.bits ) + with.offsets [ list ], 0, most ) );

}

void films::avc_blend_two ( uint16_t* to, int32_t stride, const uint16_t* first, const uint16_t* second, int32_t wide, int32_t high, const avc_blend& with, int32_t most ) {

	if ( !with.weighted ) {

		for ( int32_t y = 0; y < high; y++ )
			for ( int32_t x = 0; x < wide; x++ )
				to [ y * stride + x ] = static_cast < uint16_t > ( ( first [ y * 16 + x ] + second [ y * 16 + x ] + 1 ) >> 1 );

		return;

	}

	int32_t offset = ( with.offsets [ 0 ] + with.offsets [ 1 ] + 1 ) >> 1;

	for ( int32_t y = 0; y < high; y++ )
		for ( int32_t x = 0; x < wide; x++ )
			to [ y * stride + x ] = static_cast < uint16_t > ( stock::clamp ( ( ( first [ y * 16 + x ] * with.weights [ 0 ] + second [ y * 16 + x ] * with.weights [ 1 ] + ( 1 << with.bits ) ) >> ( with.bits + 1 ) ) + offset, 0, most ) );

}