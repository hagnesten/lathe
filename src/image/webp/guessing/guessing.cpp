#include "image/webp/guessing/guessing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

image::webp_block_mode image::webp_block_mode_read ( webp_odds& in, const uint8_t* odds ) {

	if ( !in.flag ( odds [ 0 ] ) )
		return webp_block_mode::FLAT;

	if ( !in.flag ( odds [ 1 ] ) )
		return webp_block_mode::SLOPE;

	if ( !in.flag ( odds [ 2 ] ) )
		return webp_block_mode::DOWN;

	if ( !in.flag ( odds [ 3 ] ) ) {

		if ( !in.flag ( odds [ 4 ] ) )
			return webp_block_mode::ACROSS;

		return in.flag ( odds [ 5 ] ) ? webp_block_mode::STEEP_RIGHT : webp_block_mode::DOWN_RIGHT;

	}

	if ( !in.flag ( odds [ 6 ] ) )
		return webp_block_mode::DOWN_LEFT;

	if ( !in.flag ( odds [ 7 ] ) )
		return webp_block_mode::STEEP_LEFT;

	return in.flag ( odds [ 8 ] ) ? webp_block_mode::SHALLOW_UP : webp_block_mode::SHALLOW_DOWN;

}

void image::webp_draw_luma ( webp_frame& frame, int32_t x, int32_t y, webp_mode mode, const uint8_t* modes, const int16_t* values ) {

	webp_plane& plane = frame.planes [ 0 ];
	uint8_t right [ 4 ];

	if ( mode != webp_mode::SPLIT )
		webp_guess_square ( plane, x, y, 16, mode );

	for ( int32_t i = 0; i < 4; i++ )
		right [ i ] = *plane.place ( y > 0 && x + 1 == frame.across ? x * 16 + 15 : x * 16 + 16 + i, y * 16 - 1 );

	for ( int32_t i = 0; i < 16; i++ ) {

		uint8_t* to = plane.place ( x * 16 + i % 4 * 4, y * 16 + i / 4 * 4 );

		if ( mode == webp_mode::SPLIT )
			webp_guess_block ( to, plane.stride, i % 4 == 3 ? right : to - plane.stride + 4, static_cast < webp_block_mode > ( modes [ i ] ) );

		webp_add_block ( values + i * 16, to, plane.stride );

	}

}

void image::webp_draw_chroma ( webp_plane& plane, int32_t x, int32_t y, webp_mode mode, const int16_t* values ) {

	webp_guess_square ( plane, x, y, 8, mode );

	for ( int32_t i = 0; i < 4; i++ )
		webp_add_block ( values + i * 16, plane.place ( x * 8 + i % 2 * 4, y * 8 + i / 2 * 4 ), plane.stride );

}

void image::webp_guess_square ( webp_plane& plane, int32_t x, int32_t y, int32_t side, webp_mode mode ) {

	uint8_t* to = plane.place ( x * side, y * side );
	const uint8_t* above = to - plane.stride;
	int32_t sum = 0;
	int32_t seen = 0;

	for ( int32_t i = 0; i < side; i++ ) {

		sum += ( y > 0 ? above [ i ] : 0 ) + ( x > 0 ? to [ i * plane.stride - 1 ] : 0 );
		seen += ( y > 0 ? 1 : 0 ) + ( x > 0 ? 1 : 0 );

	}

	int32_t flat = seen == 0 ? 128 : ( sum + seen / 2 ) / seen;

	for ( int32_t row = 0; row < side; row++ ) {

		uint8_t* line = to + row * plane.stride;

		for ( int32_t i = 0; i < side; i++ ) {

			if ( mode == webp_mode::FLAT )
				line [ i ] = static_cast < uint8_t > ( flat );
			else if ( mode == webp_mode::DOWN )
				line [ i ] = above [ i ];
			else if ( mode == webp_mode::ACROSS )
				line [ i ] = line [ -1 ];
			else
				line [ i ] = static_cast < uint8_t > ( stock::clamp ( line [ -1 ] + above [ i ] - above [ -1 ], 0, 255 ) );

		}
	}

}

void image::webp_guess_block ( uint8_t* to, int32_t stride, const uint8_t* right, webp_block_mode mode ) {

	uint8_t edges [ 14 ];
	uint8_t* above = edges + 5;
	int32_t sum = 4;

	for ( int32_t i = 0; i < 4; i++ ) {

		edges [ 3 - i ] = to [ i * stride - 1 ];
		above [ i ] = to [ i - stride ];
		above [ i + 4 ] = right [ i ];
		sum += edges [ 3 - i ] + above [ i ];

	}

	edges [ 4 ] = to [ -stride - 1 ];
	edges [ 13 ] = edges [ 12 ];

	const uint8_t across_last [ 3 ] = { edges [ 1 ], edges [ 0 ], edges [ 0 ] };
	uint8_t corner = edges [ 4 ];

	for ( int32_t r = 0; r < 4; r++ ) {

		for ( int32_t c = 0; c < 4; c++ ) {

			uint8_t& out = to [ r * stride + c ];

			switch ( mode ) {

				case webp_block_mode::FLAT:
					out = static_cast < uint8_t > ( sum >> 3 );

					break;

				case webp_block_mode::SLOPE:
					out = static_cast < uint8_t > ( stock::clamp ( edges [ 3 - r ] + above [ c ] - corner, 0, 255 ) );

					break;

				case webp_block_mode::DOWN:
					out = webp_blend_three ( above + c - 1 );

					break;

				case webp_block_mode::ACROSS:
					out = r == 3 ? webp_blend_three ( across_last ) : webp_blend_three ( edges + 2 - r );

					break;

				case webp_block_mode::DOWN_LEFT:
					out = webp_blend_three ( above + r + c );

					break;

				case webp_block_mode::DOWN_RIGHT:
					out = webp_blend_three ( edges + 3 - r + c );

					break;

				case webp_block_mode::STEEP_RIGHT: {

					int32_t slot = c - r / 2;

					if ( slot < 0 )
						out = webp_blend_three ( edges + 4 - r );
					else
						out = r % 2 == 0 ? webp_blend_two ( edges + 4 + slot ) : webp_blend_three ( edges + 3 + slot );

					break;

				}

				case webp_block_mode::STEEP_LEFT:
					if ( c == 3 && r > 1 )
						out = webp_blend_three ( above + r + 2 );
					else
						out = r % 2 == 0 ? webp_blend_two ( above + c + r / 2 ) : webp_blend_three ( above + c + r / 2 );

					break;

				case webp_block_mode::SHALLOW_DOWN: {

					int32_t slot = r - c / 2;

					if ( slot < 0 )
						out = webp_blend_three ( edges + 2 + c );
					else
						out = c % 2 == 0 ? webp_blend_two ( edges + 3 - slot ) : webp_blend_three ( edges + 3 - slot );

					break;

				}

				case webp_block_mode::SHALLOW_UP: {

					int32_t slot = r + c / 2;

					if ( slot > 2 )
						out = edges [ 0 ];
					else if ( c % 2 == 0 )
						out = webp_blend_two ( edges + 2 - slot );
					else
						out = slot == 2 ? webp_blend_three ( across_last ) : webp_blend_three ( edges + 1 - slot );

					break;

				}

			}

		}

	}

}

uint8_t image::webp_blend_two ( const uint8_t* edge ) {

	return static_cast < uint8_t > ( ( edge [ 0 ] + edge [ 1 ] + 1 ) >> 1 );

}

uint8_t image::webp_blend_three ( const uint8_t* edge ) {

	return static_cast < uint8_t > ( ( edge [ 0 ] + edge [ 1 ] * 2 + edge [ 2 ] + 2 ) >> 2 );

}

void image::webp_add_block ( const int16_t* values, uint8_t* to, int32_t stride ) {

	int32_t held [ 16 ];

	for ( int32_t i = 0; i < 4; i++ ) {

		int32_t even = values [ i ] + values [ i + 8 ];
		int32_t odd = values [ i ] - values [ i + 8 ];
		int32_t low = ( values [ i + 4 ] * 35468 >> 16 ) - values [ i + 12 ] - ( values [ i + 12 ] * 20091 >> 16 );
		int32_t high = values [ i + 4 ] + ( values [ i + 4 ] * 20091 >> 16 ) + ( values [ i + 12 ] * 35468 >> 16 );

		held [ i ] = even + high;
		held [ i + 4 ] = odd + low;
		held [ i + 8 ] = odd - low;
		held [ i + 12 ] = even - high;

	}

	for ( int32_t r = 0; r < 4; r++ ) {

		const int32_t* row = held + r * 4;
		int64_t even = static_cast < int64_t > ( row [ 0 ] ) + row [ 2 ];
		int64_t odd = static_cast < int64_t > ( row [ 0 ] ) - row [ 2 ];
		int64_t low = ( static_cast < int64_t > ( row [ 1 ] ) * 35468 >> 16 ) - row [ 3 ] - ( static_cast < int64_t > ( row [ 3 ] ) * 20091 >> 16 );
		int64_t high = row [ 1 ] + ( static_cast < int64_t > ( row [ 1 ] ) * 20091 >> 16 ) + ( static_cast < int64_t > ( row [ 3 ] ) * 35468 >> 16 );
		const int64_t added [ 4 ] = { even + high, odd + low, odd - low, even - high };
		uint8_t* line = to + r * stride;

		for ( int32_t i = 0; i < 4; i++ )
			line [ i ] = static_cast < uint8_t > ( stock::clamp ( line [ i ] + ( ( added [ i ] + 4 ) >> 3 ), static_cast < int64_t > ( 0 ), static_cast < int64_t > ( 255 ) ) );

	}

}

void image::webp_spread_means ( const int16_t* means, int16_t* values ) {

	int32_t held [ 16 ];

	for ( int32_t i = 0; i < 4; i++ ) {

		int32_t outer = means [ i ] + means [ i + 12 ];
		int32_t inner = means [ i + 4 ] + means [ i + 8 ];
		int32_t inner_step = means [ i + 4 ] - means [ i + 8 ];
		int32_t outer_step = means [ i ] - means [ i + 12 ];

		held [ i ] = outer + inner;
		held [ i + 4 ] = inner_step + outer_step;
		held [ i + 8 ] = outer - inner;
		held [ i + 12 ] = outer_step - inner_step;

	}

	for ( int32_t r = 0; r < 4; r++ ) {

		const int32_t* row = held + r * 4;
		int32_t outer = row [ 0 ] + row [ 3 ];
		int32_t inner = row [ 1 ] + row [ 2 ];
		int32_t inner_step = row [ 1 ] - row [ 2 ];
		int32_t outer_step = row [ 0 ] - row [ 3 ];
		const int32_t made [ 4 ] = { outer + inner, inner_step + outer_step, outer - inner, outer_step - inner_step };

		for ( int32_t i = 0; i < 4; i++ )
			values [ ( r * 4 + i ) * 16 ] = static_cast < int16_t > ( ( made [ i ] + 3 ) >> 3 );

	}

}