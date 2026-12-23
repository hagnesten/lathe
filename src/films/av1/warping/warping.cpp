#include "films/av1/warping/warping.h"
#include "films/av1/tables/filters/filters.h"
#include "stock/essentials/basics/basics.h"

int64_t films::av1_round_even ( int64_t value, int32_t shift ) {

	if ( shift == 0 )
		return value;

	int64_t half = static_cast < int64_t > ( 1 ) << ( shift - 1 );

	return value < 0 ? -( ( half - value ) >> shift ) : ( value + half ) >> shift;

}

int32_t films::av1_scale_product ( int64_t value, int32_t factor, int32_t shift ) {

	bool minus = ( value < 0 ) != ( factor < 0 );
	uint64_t size = value < 0 ? 0 - static_cast < uint64_t > ( value ) : static_cast < uint64_t > ( value );
	uint64_t by = static_cast < uint64_t > ( factor < 0 ? -factor : factor );
	uint64_t low = ( size & 0xFFFFFFFFu ) * by;
	uint64_t high = ( size >> 32 ) * by + ( low >> 32 );

	low &= 0xFFFFFFFFu;

	if ( shift > 0 ) {

		uint64_t half = static_cast < uint64_t > ( 1 ) << ( shift - 1 );

		low += half & 0xFFFFFFFFu;
		high += ( half >> 32 ) + ( low >> 32 );
		low &= 0xFFFFFFFFu;

	}

	uint64_t whole = shift >= 32 ? high >> ( shift - 32 ) : ( high >> shift ) >= 0x80000000u ? 0x7FFFFFFFu : ( high << ( 32 - shift ) ) | ( low >> shift );
	int32_t out = static_cast < int32_t > ( stock::min < uint64_t > ( whole, 0x7FFFFFFFu ) );

	return minus ? -out : out;

}

int32_t films::av1_quotient ( int64_t by, int32_t& shift ) {

	uint64_t size = by < 0 ? 0 - static_cast < uint64_t > ( by ) : static_cast < uint64_t > ( by );
	int32_t top = 63 - __builtin_clzll ( size );
	uint64_t rest = size - ( static_cast < uint64_t > ( 1 ) << top );
	uint64_t at = top > AV1_QUOTIENT_BITS ? ( rest + ( static_cast < uint64_t > ( 1 ) << ( top - AV1_QUOTIENT_BITS - 1 ) ) ) >> ( top - AV1_QUOTIENT_BITS ) : rest << ( AV1_QUOTIENT_BITS - top );

	shift = top + AV1_QUOTIENT_PLACES;

	return by < 0 ? -av1_quotients [ at ] : av1_quotients [ at ];

}

bool films::av1_slant_of ( const av1_warp& warp, av1_slant& out ) {

	const int32_t* terms = warp.terms;

	if ( terms [ 2 ] <= 0 )
		return false;

	int32_t shift = 0;
	int32_t factor = av1_quotient ( terms [ 2 ], shift );
	int64_t across = static_cast < int64_t > ( terms [ 4 ] ) * AV1_WARP_ONE;
	int64_t both = static_cast < int64_t > ( terms [ 3 ] ) * terms [ 4 ];
	int32_t parts [ 4 ] = {
		terms [ 2 ] - AV1_WARP_ONE,
		terms [ 3 ],
		static_cast < int32_t > ( stock::clamp < int64_t > ( av1_scale_product ( across, factor, shift ), -32768, 32767 ) ),
		static_cast < int32_t > ( stock::clamp < int64_t > ( static_cast < int64_t > ( terms [ 5 ] ) - av1_scale_product ( both, factor, shift ) - AV1_WARP_ONE, -32768, 32767 ) )
	};

	for ( int32_t& one : parts )
		one = static_cast < int32_t > ( av1_round_even ( stock::clamp ( one, -32768, 32767 ), 6 ) ) * 64;

	out.across_x = parts [ 0 ];
	out.across_y = parts [ 1 ];
	out.down_x = parts [ 2 ];
	out.down_y = parts [ 3 ];

	for ( int32_t& one : parts )
		one = one < 0 ? -one : one;

	return 4 * parts [ 0 ] + 7 * parts [ 1 ] < AV1_WARP_ONE && 4 * parts [ 2 ] + 4 * parts [ 3 ] < AV1_WARP_ONE;

}

int32_t films::av1_sample_product ( int32_t a, int32_t b ) {

	return ( ( a * b ) >> 2 ) + a + b;

}

bool films::av1_warp_fit ( av1_tile& tile ) {

	const av1_move& move = tile.now->moves [ 0 ];
	int32_t middle_y = tile.row * 4 + tile.high * 2 - 1;
	int32_t middle_x = tile.col * 4 + tile.wide * 2 - 1;
	int64_t a [ 3 ] = { };
	int64_t x [ 2 ] = { };
	int64_t y [ 2 ] = { };

	for ( int32_t i = 0; i < tile.sample_count; i++ ) {

		int32_t from_y = tile.samples [ i ] [ 0 ] - middle_y * 8;
		int32_t from_x = tile.samples [ i ] [ 1 ] - middle_x * 8;
		int32_t to_y = tile.samples [ i ] [ 2 ] - middle_y * 8 - move.row;
		int32_t to_x = tile.samples [ i ] [ 3 ] - middle_x * 8 - move.col;
		int32_t far_x = from_x < to_x ? to_x - from_x : from_x - to_x;
		int32_t far_y = from_y < to_y ? to_y - from_y : from_y - to_y;

		if ( far_x >= AV1_SAMPLE_REACH || far_y >= AV1_SAMPLE_REACH )
			continue;

		a [ 0 ] += av1_sample_product ( from_x, from_x ) + 8;
		a [ 1 ] += av1_sample_product ( from_x, from_y ) + 4;
		a [ 2 ] += av1_sample_product ( from_y, from_y ) + 8;
		x [ 0 ] += av1_sample_product ( from_x, to_x ) + 8;
		x [ 1 ] += av1_sample_product ( from_y, to_x ) + 4;
		y [ 0 ] += av1_sample_product ( from_x, to_y ) + 4;
		y [ 1 ] += av1_sample_product ( from_y, to_y ) + 8;

	}

	int64_t area = a [ 0 ] * a [ 2 ] - a [ 1 ] * a [ 1 ];

	if ( area == 0 )
		return false;

	int32_t shift = 0;
	int32_t factor = av1_quotient ( area, shift );

	shift -= 16;

	if ( shift < 0 ) {

		factor *= 1 << -shift;
		shift = 0;

	}

	int32_t* terms = tile.warp.terms;
	int32_t far = AV1_WARP_HALF - 1;

	terms [ 2 ] = stock::clamp ( av1_scale_product ( a [ 2 ] * x [ 0 ] - a [ 1 ] * x [ 1 ], factor, shift ), AV1_WARP_ONE - far, AV1_WARP_ONE + far );
	terms [ 3 ] = stock::clamp ( av1_scale_product ( a [ 0 ] * x [ 1 ] - a [ 1 ] * x [ 0 ], factor, shift ), -far, far );
	terms [ 4 ] = stock::clamp ( av1_scale_product ( a [ 2 ] * y [ 0 ] - a [ 1 ] * y [ 1 ], factor, shift ), -far, far );
	terms [ 5 ] = stock::clamp ( av1_scale_product ( a [ 0 ] * y [ 1 ] - a [ 1 ] * y [ 0 ], factor, shift ), AV1_WARP_ONE - far, AV1_WARP_ONE + far );

	int64_t across = move.col * 8192 - ( static_cast < int64_t > ( middle_x ) * ( terms [ 2 ] - AV1_WARP_ONE ) + static_cast < int64_t > ( middle_y ) * terms [ 3 ] );
	int64_t down = move.row * 8192 - ( static_cast < int64_t > ( middle_x ) * terms [ 4 ] + static_cast < int64_t > ( middle_y ) * ( terms [ 5 ] - AV1_WARP_ONE ) );

	terms [ 0 ] = static_cast < int32_t > ( stock::clamp < int64_t > ( across, -AV1_WARP_REACH, AV1_WARP_REACH - 1 ) );
	terms [ 1 ] = static_cast < int32_t > ( stock::clamp < int64_t > ( down, -AV1_WARP_REACH, AV1_WARP_REACH - 1 ) );
	tile.warp.kind = av1_warp_kind::FREE;

	av1_slant slant;

	return av1_slant_of ( tile.warp, slant );

}