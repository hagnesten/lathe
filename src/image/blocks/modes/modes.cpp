#include "image/blocks/modes/modes.h"
#include "image/blocks/laying/laying.h"
#include "image/blocks/parts/parts.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

constinit const image::mode_shape image::mode_shapes [ MODES_MOST ] = {
	{ 3, 4, 0, 0, 4, 0, 2, 3, 0 },
	{ 2, 6, 0, 0, 6, 0, 1, 3, 0 },
	{ 3, 6, 0, 0, 5, 0, 0, 2, 0 },
	{ 2, 6, 0, 0, 7, 0, 2, 2, 0 },
	{ 1, 0, 2, 1, 5, 6, 0, 2, 3 },
	{ 1, 0, 2, 0, 7, 8, 0, 2, 2 },
	{ 1, 0, 0, 0, 7, 7, 2, 4, 0 },
	{ 2, 6, 0, 0, 5, 5, 2, 2, 0 }
};

int32_t image::modes_share ( int32_t bits, int32_t pick ) {

	const int32_t shares [ 3 ] [ 16 ] = { { 0, 21, 43, 64 }, { 0, 9, 18, 27, 37, 46, 55, 64 }, { 0, 4, 9, 13, 17, 21, 26, 30, 34, 38, 43, 47, 51, 55, 60, 64 } };

	return shares [ bits - 2 ] [ pick ];

}

int32_t image::modes_value ( const mode_shape& shape, const mode_block& block, int32_t part, int32_t end, int32_t channel ) {

	int32_t bits = channel == 3 ? shape.alpha_bits : shape.color_bits;
	int32_t value = block.ends [ part ] [ end ] [ channel ];

	if ( bits == 0 )
		return 255;

	if ( shape.lows > 0 ) {

		value = value << 1 | block.lows [ part ] [ end ];
		bits++;

	}

	value <<= 8 - bits;

	return value | value >> bits;

}

float image::modes_pick ( const block_points& points, const int32_t ends [ 2 ] [ 4 ], int32_t first, int32_t bits, uint8_t* picks ) {

	float table [ 16 ] [ 4 ];
	float error = 0.0f;
	int32_t count = 1 << bits;

	for ( int32_t k = 0; k < count; k++ )
		for ( int32_t c = 0; c < points.channels; c++ )
			table [ k ] [ c ] = static_cast < float > ( ( ends [ 0 ] [ first + c ] * ( 64 - modes_share ( bits, k ) ) + ends [ 1 ] [ first + c ] * modes_share ( bits, k ) + 32 ) >> 6 );

	for ( int32_t i = 0; i < points.count; i++ ) {

		float best = stock::float_infinity;

		for ( int32_t k = 0; k < count; k++ ) {

			float away = 0.0f;

			for ( int32_t c = 0; c < points.channels; c++ )
				away += ( points.values [ i ] [ c ] - table [ k ] [ c ] ) * ( points.values [ i ] [ c ] - table [ k ] [ c ] );

			if ( away < best ) {

				best = away;
				picks [ points.places [ i ] ] = static_cast < uint8_t > ( k );

			}

		}

		error += best;

	}

	return error;

}

int32_t image::modes_nearest ( float value, int32_t bits, int32_t low ) {

	int32_t most = ( 1 << bits ) - 1;

	if ( low < 0 )
		return stock::clamp ( static_cast < int32_t > ( value * static_cast < float > ( most ) / 255.0f + 0.5f ), 0, most );

	float wanted = ( value * static_cast < float > ( most * 2 + 1 ) / 255.0f - static_cast < float > ( low ) ) * 0.5f;

	return stock::clamp ( static_cast < int32_t > ( wanted + 0.5f ), 0, most );

}

void image::modes_ends ( const mode_shape& shape, const float* from, const float* to, int32_t first, int32_t channels, bool solid, mode_block& block, int32_t part ) {

	const float* wanted [ 2 ] = { from, to };
	float away [ 2 ] [ 2 ] = { };

	for ( int32_t end = 0; end < 2; end++ ) {

		for ( int32_t low = 0; low < 2 && shape.lows > 0; low++ ) {

			block.lows [ part ] [ end ] = low;

			for ( int32_t c = 0; c < channels; c++ ) {

				block.ends [ part ] [ end ] [ first + c ] = modes_nearest ( wanted [ end ] [ c ], first + c == 3 ? shape.alpha_bits : shape.color_bits, low );

				float apart = wanted [ end ] [ c ] - static_cast < float > ( modes_value ( shape, block, part, end, first + c ) );

				away [ end ] [ low ] += apart * apart;

			}

		}

	}

	for ( int32_t end = 0; end < 2; end++ ) {

		int32_t low = -1;

		if ( shape.lows == 1 )
			low = away [ 0 ] [ 1 ] + away [ 1 ] [ 1 ] < away [ 0 ] [ 0 ] + away [ 1 ] [ 0 ];
		else if ( shape.lows == 2 )
			low = ( solid && shape.alpha_bits > 0 ) || away [ end ] [ 1 ] < away [ end ] [ 0 ];

		block.lows [ part ] [ end ] = stock::max ( low, 0 );

		for ( int32_t c = 0; c < channels; c++ )
			block.ends [ part ] [ end ] [ first + c ] = modes_nearest ( wanted [ end ] [ c ], first + c == 3 ? shape.alpha_bits : shape.color_bits, low );

	}

}

float image::modes_fit ( const mode_shape& shape, const block_points& points, int32_t first, int32_t bits, bool solid, mode_block& block, int32_t part, uint8_t* picks ) {

	float from [ 4 ];
	float to [ 4 ];
	float best = stock::float_infinity;

	fitting_line ( points, from, to );

	for ( int32_t turn = 0; turn < 4; turn++ ) {

		mode_block trial = block;
		int32_t ends [ 2 ] [ 4 ];
		uint8_t placed [ BLOCK_PIXELS ] = { };
		float shares [ BLOCK_PIXELS ];

		modes_ends ( shape, from, to, first, points.channels, solid, trial, part );

		for ( int32_t end = 0; end < 2; end++ )
			for ( int32_t c = 0; c < points.channels; c++ )
				ends [ end ] [ first + c ] = modes_value ( shape, trial, part, end, first + c );

		float error = modes_pick ( points, ends, first, bits, placed );

		if ( error >= best )
			break;

		best = error;
		stock::bytes_copy ( block.ends [ part ], trial.ends [ part ], sizeof ( block.ends [ part ] ) );
		stock::bytes_copy ( block.lows [ part ], trial.lows [ part ], sizeof ( block.lows [ part ] ) );

		for ( int32_t i = 0; i < points.count; i++ ) {

			picks [ points.places [ i ] ] = placed [ points.places [ i ] ];
			shares [ i ] = static_cast < float > ( modes_share ( bits, placed [ points.places [ i ] ] ) ) / 64.0f;

		}

		if ( error == 0.0f || !fitting_solve ( points, shares, from, to ) )
			break;

	}

	return best;

}

void image::modes_try ( const mode_source& source, int32_t mode, int32_t part, int32_t turn, int32_t swapped, mode_block& best ) {

	const mode_shape& shape = mode_shapes [ mode ];
	mode_block block;
	bool apart = shape.second_bits > 0;
	int32_t channels = apart || shape.alpha_bits == 0 ? 3 : 4;

	block.mode = mode;
	block.part = part;
	block.turn = turn;
	block.swapped = swapped;

	for ( int32_t p = 0; p < shape.parts && block.error < best.error; p++ ) {

		block_points points;

		points.channels = channels;

		for ( int32_t i = 0; i < BLOCK_PIXELS; i++ ) {

			if ( parts_of ( shape.parts, part, i ) != p )
				continue;

			for ( int32_t c = 0; c < channels; c++ )
				points.values [ points.count ] [ c ] = source.rgba [ i * 4 + ( turn > 0 && c == turn - 1 ? 3 : c ) ];

			points.places [ points.count++ ] = i;

		}

		block.error += modes_fit ( shape, points, 0, swapped ? shape.second_bits : shape.pick_bits, source.solid, block, p, swapped ? block.seconds : block.picks );

	}

	if ( apart && block.error < best.error ) {

		block_points points;

		points.channels = 1;
		points.count = BLOCK_PIXELS;

		for ( int32_t i = 0; i < BLOCK_PIXELS; i++ ) {

			points.values [ i ] [ 0 ] = source.rgba [ i * 4 + ( turn > 0 ? turn - 1 : 3 ) ];
			points.places [ i ] = i;

		}

		block.error += modes_fit ( shape, points, 3, swapped ? shape.pick_bits : shape.second_bits, source.solid, block, 0, swapped ? block.picks : block.seconds );

	}

	if ( block.error < best.error )
		best = block;

}

void image::modes_rank ( const mode_source& source, int32_t parts, int32_t choices, int32_t* order, int32_t wanted ) {

	float errors [ BLOCK_PARTS ];

	for ( int32_t which = 0; which < choices; which++ ) {

		errors [ which ] = 0.0f;

		for ( int32_t p = 0; p < parts; p++ ) {

			block_points points;

			points.channels = source.solid ? 3 : 4;

			for ( int32_t i = 0; i < BLOCK_PIXELS; i++ ) {

				if ( parts_of ( parts, which, i ) != p )
					continue;

				for ( int32_t c = 0; c < points.channels; c++ )
					points.values [ points.count ] [ c ] = source.rgba [ i * 4 + c ];

				points.count++;

			}

			errors [ which ] += fitting_spread ( points );

		}

	}

	for ( int32_t k = 0; k < wanted; k++ ) {

		order [ k ] = 0;

		for ( int32_t which = 1; which < choices; which++ )
			if ( errors [ which ] < errors [ order [ k ] ] )
				order [ k ] = which;

		errors [ order [ k ] ] = stock::float_infinity;

	}

}

void image::modes_write ( mode_block& block, uint8_t* out ) {

	const mode_shape& shape = mode_shapes [ block.mode ];
	laid_bits bits;

	for ( int32_t p = 0; p < shape.parts; p++ ) {

		int32_t first = parts_first ( shape.parts, block.part, p );
		bool flip = block.picks [ first ] >> ( shape.pick_bits - 1 ) != 0;
		bool flip_second = shape.second_bits > 0 && block.seconds [ 0 ] >> ( shape.second_bits - 1 ) != 0;
		bool flip_color = block.swapped ? flip_second : flip;
		bool flip_alpha = shape.second_bits == 0 ? flip : block.swapped ? flip : flip_second;

		for ( int32_t c = 0; c < 4; c++ )
			if ( c == 3 ? flip_alpha : flip_color )
				stock::swap ( block.ends [ p ] [ 0 ] [ c ], block.ends [ p ] [ 1 ] [ c ] );

		if ( flip )
			stock::swap ( block.lows [ p ] [ 0 ], block.lows [ p ] [ 1 ] );

		for ( int32_t i = 0; i < BLOCK_PIXELS; i++ ) {

			if ( flip && parts_of ( shape.parts, block.part, i ) == p )
				block.picks [ i ] = static_cast < uint8_t > ( ( 1 << shape.pick_bits ) - 1 - block.picks [ i ] );

			if ( flip_second )
				block.seconds [ i ] = static_cast < uint8_t > ( ( 1 << shape.second_bits ) - 1 - block.seconds [ i ] );

		}

	}

	bits.put ( 1u << block.mode, block.mode + 1 );
	bits.put ( static_cast < uint32_t > ( block.part ), shape.part_bits );
	bits.put ( static_cast < uint32_t > ( block.turn ), shape.turn_bits );
	bits.put ( static_cast < uint32_t > ( block.swapped ), shape.swap_bits );

	for ( int32_t c = 0; c < 4; c++ )
		for ( int32_t p = 0; p < shape.parts; p++ )
			for ( int32_t end = 0; end < 2; end++ )
				bits.put ( static_cast < uint32_t > ( block.ends [ p ] [ end ] [ c ] ), c == 3 ? shape.alpha_bits : shape.color_bits );

	for ( int32_t p = 0; p < shape.parts; p++ )
		for ( int32_t end = 0; end < shape.lows; end++ )
			bits.put ( static_cast < uint32_t > ( block.lows [ p ] [ end ] ), 1 );

	for ( int32_t i = 0; i < BLOCK_PIXELS; i++ )
		bits.put ( block.picks [ i ], shape.pick_bits - ( i == parts_first ( shape.parts, block.part, parts_of ( shape.parts, block.part, i ) ) ? 1 : 0 ) );

	for ( int32_t i = 0; i < BLOCK_PIXELS && shape.second_bits > 0; i++ )
		bits.put ( block.seconds [ i ], shape.second_bits - ( i == 0 ? 1 : 0 ) );

	bits.close ( out );

}

void image::modes_encode ( const uint8_t* rgba, effort care, uint8_t* out ) {

	const int32_t tries [ 3 ] = { 1, 6, 32 };
	const float enough [ 3 ] = { 192.0f, 24.0f, 0.0f };
	int32_t wanted = tries [ static_cast < int32_t > ( care ) ];
	float fine = enough [ static_cast < int32_t > ( care ) ];
	mode_source source;
	mode_block best;
	int32_t order [ BLOCK_PARTS ];

	stock::bytes_copy ( source.rgba, rgba, sizeof ( source.rgba ) );

	for ( int32_t i = 0; i < BLOCK_PIXELS; i++ )
		source.solid = source.solid && rgba [ i * 4 + 3 ] == 255;

	best.error = stock::float_infinity;
	modes_try ( source, 6, 0, 0, 0, best );

	for ( int32_t turn = 0; turn < 4 && best.error > fine; turn++ ) {

		modes_try ( source, 5, 0, turn, 0, best );

		if ( care != effort::QUICK ) {

			modes_try ( source, 4, 0, turn, 0, best );
			modes_try ( source, 4, 0, turn, 1, best );

		}

	}

	if ( best.error > fine ) {

		modes_rank ( source, 2, BLOCK_PARTS, order, wanted );

		for ( int32_t k = 0; k < wanted; k++ ) {

			modes_try ( source, source.solid ? 1 : 7, order [ k ], 0, 0, best );

			if ( source.solid )
				modes_try ( source, 3, order [ k ], 0, 0, best );

		}

	}

	if ( source.solid && care != effort::QUICK && best.error > fine ) {

		modes_rank ( source, 3, BLOCK_PARTS, order, wanted );

		for ( int32_t k = 0; k < wanted; k++ ) {

			modes_try ( source, 2, order [ k ], 0, 0, best );

			if ( order [ k ] < 16 )
				modes_try ( source, 0, order [ k ], 0, 0, best );

		}

	}

	modes_write ( best, out );

}