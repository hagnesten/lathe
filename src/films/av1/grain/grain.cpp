#include "films/av1/grain/grain.h"
#include "films/av1/tables/noise/noise.h"
#include "jobs/loops/loops.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/allocator/allocator.h"

int32_t films::av1_grain_random ( uint32_t& state, int32_t bits ) {

	uint32_t bit = ( state ^ ( state >> 1 ) ^ ( state >> 3 ) ^ ( state >> 12 ) ) & 1u;

	state = ( state >> 1 ) | ( bit << 15 );

	return static_cast < int32_t > ( ( state >> ( 16 - bits ) ) & ( ( 1u << bits ) - 1 ) );

}

int32_t films::av1_grain_round ( int32_t value, int32_t shift ) {

	return shift ? ( value + ( 1 << ( shift - 1 ) ) ) >> shift : value;

}

bool films::av1_grain_has ( const av1_grain& by, int32_t plane ) {

	return plane == 0 ? by.luma_count > 0 : by.from_luma || by.color_count [ plane - 1 ] > 0;

}

void films::av1_grain_luma ( const av1_grain& by, int32_t depth, av1_grain_work& work ) {

	uint32_t state = static_cast < uint32_t > ( by.seed );
	int16_t ( &grain ) [ AV1_GRAIN_HIGH ] [ AV1_GRAIN_WIDE ] = work.grains [ 0 ];

	if ( by.luma_count == 0 )
		return;

	for ( int32_t y = 0; y < AV1_GRAIN_HIGH; y++ )
		for ( int32_t x = 0; x < AV1_GRAIN_WIDE; x++ )
			grain [ y ] [ x ] = static_cast < int16_t > ( av1_grain_round ( av1_noise [ av1_grain_random ( state, 11 ) ], 12 - depth + by.noise_shift ) );

	for ( int32_t y = 3; y < AV1_GRAIN_HIGH; y++ )
		for ( int32_t x = 3; x < AV1_GRAIN_WIDE - 3; x++ ) {

			int32_t sum = 0;
			int32_t at = 0;

			for ( int32_t row = -by.reach; row <= 0; row++ )
				for ( int32_t col = -by.reach; col <= ( row ? by.reach : -1 ); col++ )
					sum += grain [ y + row ] [ x + col ] * by.luma_mix [ at++ ];

			grain [ y ] [ x ] = static_cast < int16_t > ( stock::clamp ( grain [ y ] [ x ] + av1_grain_round ( sum, by.mix_shift ), work.least, work.most ) );

		}

}

void films::av1_grain_color ( const av1_grain& by, const raw_picture& like, int32_t plane, av1_grain_work& work ) {

	uint32_t state = static_cast < uint32_t > ( by.seed ) ^ ( plane == 1 ? 0xB524u : 0x49D8u );
	int16_t ( &grain ) [ AV1_GRAIN_HIGH ] [ AV1_GRAIN_WIDE ] = work.grains [ plane ];
	int32_t wide = like.across ? AV1_GRAIN_HALF_WIDE : AV1_GRAIN_WIDE;
	int32_t high = like.down ? AV1_GRAIN_HALF_HIGH : AV1_GRAIN_HIGH;
	const int8_t* mix = by.color_mix [ plane - 1 ];

	if ( !av1_grain_has ( by, plane ) )
		return;

	for ( int32_t y = 0; y < high; y++ )
		for ( int32_t x = 0; x < wide; x++ )
			grain [ y ] [ x ] = static_cast < int16_t > ( av1_grain_round ( av1_noise [ av1_grain_random ( state, 11 ) ], 12 - like.depth + by.noise_shift ) );

	for ( int32_t y = 3; y < high; y++ )
		for ( int32_t x = 3; x < wide - 3; x++ ) {

			int32_t sum = 0;
			int32_t at = 0;

			for ( int32_t row = -by.reach; row <= 0; row++ )
				for ( int32_t col = -by.reach; col <= ( row ? by.reach : -1 ); col++ )
					sum += grain [ y + row ] [ x + col ] * mix [ at++ ];

			if ( by.luma_count > 0 ) {

				int32_t luma = 0;

				for ( int32_t i = 0; i <= like.down; i++ )
					for ( int32_t j = 0; j <= like.across; j++ )
						luma += work.grains [ 0 ] [ ( ( y - 3 ) << like.down ) + 3 + i ] [ ( ( x - 3 ) << like.across ) + 3 + j ];

				sum += av1_grain_round ( luma, like.across + like.down ) * mix [ at ];

			}

			grain [ y ] [ x ] = static_cast < int16_t > ( stock::clamp ( grain [ y ] [ x ] + av1_grain_round ( sum, by.mix_shift ), work.least, work.most ) );

		}

}

void films::av1_grain_scale ( const uint8_t ( *points ) [ 2 ], int32_t count, uint8_t ( &out ) [ 257 ] ) {

	if ( count == 0 )
		return;

	for ( int32_t x = 0; x < points [ 0 ] [ 0 ]; x++ )
		out [ x ] = points [ 0 ] [ 1 ];

	for ( int32_t i = 0; i < count - 1; i++ ) {

		int32_t far = points [ i + 1 ] [ 0 ] - points [ i ] [ 0 ];

		if ( far <= 0 )
			continue;

		int32_t slope = ( points [ i + 1 ] [ 1 ] - points [ i ] [ 1 ] ) * ( ( 65536 + ( far >> 1 ) ) / far );

		for ( int32_t x = 0; x < far; x++ )
			out [ points [ i ] [ 0 ] + x ] = static_cast < uint8_t > ( points [ i ] [ 1 ] + ( ( x * slope + 32768 ) >> 16 ) );

	}

	for ( int32_t x = points [ count - 1 ] [ 0 ]; x < 257; x++ )
		out [ x ] = points [ count - 1 ] [ 1 ];

}

void films::av1_grain_stripe ( const av1_grain& by, const av1_grain_work& work, const raw_picture& like, int32_t planes, int32_t stripe, stock::list < int16_t >* noise ) {

	uint32_t state = static_cast < uint32_t > ( by.seed ) ^ ( static_cast < uint32_t > ( ( stripe * 37 + 178 ) & 255 ) << 8 ) ^ static_cast < uint32_t > ( ( stripe * 173 + 105 ) & 255 );

	for ( int32_t x = 0; x < ( like.width + 1 ) / 2; x += 16 ) {

		int32_t random = av1_grain_random ( state, 8 );

		for ( int32_t plane = 0; plane < planes; plane++ ) {

			int32_t across = plane ? like.across : 0;
			int32_t down = plane ? like.down : 0;
			int32_t from_x = across ? 6 + ( random >> 4 ) : 9 + ( random >> 4 ) * 2;
			int32_t from_y = down ? 6 + ( random & 15 ) : 9 + ( random & 15 ) * 2;
			int32_t wide = ( like.width + across ) >> across;
			int32_t left = across ? x : x * 2;
			int16_t* to = noise [ plane ].data ( ) + static_cast < int64_t > ( stripe ) * AV1_GRAIN_STRIPE * wide + left;

			for ( int32_t i = 0; i < AV1_GRAIN_STRIPE >> down; i++ )
				for ( int32_t j = 0; j < stock::min ( AV1_GRAIN_STRIPE >> across, wide - left ); j++ ) {

					int16_t& out = to [ static_cast < int64_t > ( i ) * wide + j ];
					int32_t value = work.grains [ plane ] [ from_y + i ] [ from_x + j ];

					if ( by.overlap && x > 0 && j < ( across ? 1 : 2 ) ) {

						int32_t old_share = across ? 23 : j ? 17 : 27;
						int32_t new_share = across ? 22 : j ? 27 : 17;

						value = stock::clamp ( av1_grain_round ( out * old_share + value * new_share, 5 ), work.least, work.most );

					}

					out = static_cast < int16_t > ( value );

				}

		}

	}

}

int32_t films::av1_grain_noise ( const av1_grain& by, const av1_grain_work& work, const raw_picture& like, int32_t plane, int32_t x, int32_t y, const int16_t* noise ) {

	int32_t across = plane ? like.across : 0;
	int32_t down = plane ? like.down : 0;
	int32_t wide = ( like.width + across ) >> across;
	int32_t stripe = y >> ( 5 - down );
	int32_t row = y - ( stripe << ( 5 - down ) );
	const int16_t* here = noise + static_cast < int64_t > ( stripe ) * AV1_GRAIN_STRIPE * wide;
	int32_t value = here [ static_cast < int64_t > ( row ) * wide + x ];

	if ( !by.overlap || stripe == 0 || row >= ( down ? 1 : 2 ) )
		return value;

	int32_t old = noise [ ( static_cast < int64_t > ( stripe - 1 ) * AV1_GRAIN_STRIPE + row + ( 32 >> down ) ) * wide + x ];
	int32_t old_share = down ? 23 : row ? 17 : 27;
	int32_t new_share = down ? 22 : row ? 27 : 17;

	return stock::clamp ( av1_grain_round ( old * old_share + value * new_share, 5 ), work.least, work.most );

}

int32_t films::av1_grain_look ( const uint8_t ( &scale ) [ 257 ], int32_t value, int32_t depth ) {

	int32_t shift = depth - 8;
	int32_t at = value >> shift;

	if ( shift == 0 || at >= 255 )
		return scale [ stock::min ( at, 255 ) ];

	return scale [ at ] + av1_grain_round ( ( scale [ at + 1 ] - scale [ at ] ) * ( value - ( at << shift ) ), shift );

}

void films::av1_grain_row ( const av1_grain& by, const av1_grain_work& work, const raw_picture& from, raw_picture& to, int32_t plane, int32_t y, const int16_t* noise ) {

	int32_t across = plane ? from.across : 0;
	int32_t down = plane ? from.down : 0;
	int32_t wide = ( from.width + across ) >> across;
	int32_t up = from.depth - 8;
	int32_t top = ( 1 << from.depth ) - 1;
	int32_t least = by.narrow ? 16 << up : 0;
	int32_t most = by.narrow ? ( plane && from.space != 7 ? 240 : 235 ) << up : top;
	const uint16_t* line = from.planes [ plane ].data ( ) + static_cast < int64_t > ( y ) * from.strides [ plane ];
	const uint16_t* luma = from.planes [ 0 ].data ( ) + static_cast < int64_t > ( y << down ) * from.strides [ 0 ];
	uint16_t* out = to.planes [ plane ].data ( ) + static_cast < int64_t > ( y ) * to.strides [ plane ];
	bool has = av1_grain_has ( by, plane );

	for ( int32_t x = 0; x < wide; x++ ) {

		int32_t own = line [ x ];
		int32_t like = own;

		if ( !has ) {

			out [ x ] = line [ x ];
			continue;

		}

		if ( plane ) {

			int32_t near = luma [ x << across ];

			if ( across )
				near = ( near + luma [ stock::min ( ( x << 1 ) + 1, from.width - 1 ) ] + 1 ) >> 1;

			like = near;

			if ( !by.from_luma ) {

				int32_t mixed = near * ( by.luma_scale [ plane - 1 ] - 128 ) + own * ( by.color_scale [ plane - 1 ] - 128 );

				like = stock::clamp ( ( mixed >> 6 ) + ( by.offset [ plane - 1 ] - 256 ) * ( 1 << up ), 0, top );

			}

		}

		int32_t change = av1_grain_round ( av1_grain_look ( work.scales [ plane ], like, from.depth ) * av1_grain_noise ( by, work, from, plane, x, y, noise ), by.scale );

		out [ x ] = static_cast < uint16_t > ( stock::clamp ( own + change, least, most ) );

	}

}

void films::av1_grain_add ( av1_decoder& of, const av1_grain& by, const raw_picture& from, raw_picture& to, jobs::pool& on ) {

	av1_grain_work* work = stock::create < av1_grain_work > ( stock::memory_tag::DATA );
	int32_t planes = of.sequence.gray ? 1 : 3;
	int32_t stripes = ( from.height + 31 ) / 32;

	work->least = -( 128 << ( from.depth - 8 ) );
	work->most = ( 128 << ( from.depth - 8 ) ) - 1;
	av1_grain_luma ( by, from.depth, *work );

	for ( int32_t plane = 0; plane < planes; plane++ ) {

		int32_t wide = ( from.width + ( plane ? from.across : 0 ) ) >> ( plane ? from.across : 0 );
		bool like_luma = plane == 0 || by.from_luma;

		if ( plane )
			av1_grain_color ( by, from, plane, *work );

		av1_grain_scale ( like_luma ? by.luma : by.color [ plane - 1 ], like_luma ? by.luma_count : by.color_count [ plane - 1 ], work->scales [ plane ] );
		of.noise [ plane ].fill ( static_cast < int64_t > ( stripes ) * AV1_GRAIN_STRIPE * wide, static_cast < int16_t > ( 0 ) );

	}

	jobs::parallel_for ( on, stripes, 1, [ & ] ( const jobs::piece& part ) {

		for ( int64_t i = part.begin; i < part.end; i++ )
			av1_grain_stripe ( by, *work, from, planes, static_cast < int32_t > ( i ), of.noise );

	} );

	for ( int32_t plane = 0; plane < planes; plane++ )
		jobs::parallel_for ( on, ( from.height + ( plane ? from.down : 0 ) ) >> ( plane ? from.down : 0 ), 16, [ & ] ( const jobs::piece& part ) {

			for ( int64_t y = part.begin; y < part.end; y++ )
				av1_grain_row ( by, *work, from, to, plane, static_cast < int32_t > ( y ), of.noise [ plane ].data ( ) );

		} );

	stock::destroy ( work );

}