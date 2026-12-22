#include "image/blocks/bright/bright.h"
#include "image/blocks/parts/parts.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

constinit const image::bright_shape image::bright_shapes [ BRIGHT_MOST ] = {
	{ 0, 2, 2, 10, { 5, 5, 5 }, "g244 b244 b344 r009 g009 b009 r104 g344 g203 g104 b300 g303 b104 b311 b203 r204 b322 r304 b333" },
	{ 1, 2, 2, 7, { 6, 6, 6 }, "g255 g344 g355 r006 b300 b311 b244 g006 b255 b322 g244 b006 b333 b355 b344 r105 g203 g105 g303 b105 b203 r205 r305" },
	{ 2, 5, 2, 11, { 5, 4, 4 }, "r009 g009 b009 r104 r0aa g203 g103 g0aa b300 g303 b103 b0aa b311 b203 r204 b322 r304 b333" },
	{ 6, 5, 2, 11, { 4, 5, 4 }, "r009 g009 b009 r103 r0aa g344 g203 g104 g0aa g303 b103 b0aa b311 b203 r203 b300 b322 r303 g244 b333" },
	{ 10, 5, 2, 11, { 4, 4, 5 }, "r009 g009 b009 r103 r0aa b244 g203 g103 g0aa b300 g303 b104 b0aa b203 r203 b311 b322 r303 b344 b333" },
	{ 14, 5, 2, 9, { 5, 5, 5 }, "r008 b244 g008 g244 b008 b344 r104 g344 g203 g104 b300 g303 b104 b311 b203 r204 b322 r304 b333" },
	{ 18, 5, 2, 8, { 6, 5, 5 }, "r007 g344 b244 g007 b322 g244 b007 b333 b344 r105 g203 g104 b300 g303 b104 b311 b203 r205 r305" },
	{ 22, 5, 2, 8, { 5, 6, 5 }, "r007 b300 b244 g007 g255 g244 b007 g355 b344 r104 g344 g203 g105 g303 b104 b311 b203 r204 b322 r304 b333" },
	{ 26, 5, 2, 8, { 5, 5, 6 }, "r007 b311 b244 g007 b255 g244 b007 b355 b344 r104 g344 g203 g104 b300 g303 b105 b203 r204 b322 r304 b333" },
	{ 30, 5, 2, 6, { 6, 6, 6 }, "r005 g344 b300 b311 b244 g005 g255 b255 b322 g244 b005 g355 b333 b355 b344 r105 g203 g105 g303 b105 b203 r205 r305" },
	{ 3, 5, 1, 10, { 10, 10, 10 }, "r009 g009 b009 r109 g109 b109" },
	{ 7, 5, 1, 11, { 9, 9, 9 }, "r009 g009 b009 r108 r0aa g108 g0aa b108 b0aa" },
	{ 11, 5, 1, 12, { 8, 8, 8 }, "r009 g009 b009 r107 r0ba g107 g0ba b107 b0ba" },
	{ 15, 5, 1, 16, { 4, 4, 4 }, "r009 g009 b009 r103 r0fa g103 g0fa b103 b0fa" }
};

void image::bright_fields ( const bright_shape& shape, laid_bits& bits, const int32_t ends [ 2 ] [ 2 ] [ 3 ] ) {

	for ( const char* at = shape.fields; *at; at += at [ 4 ] ? 5 : 4 ) {

		int32_t channel = at [ 0 ] == 'r' ? 0 : at [ 0 ] == 'g' ? 1 : 2;
		int32_t value = ends [ ( at [ 1 ] - '0' ) / 2 ] [ ( at [ 1 ] - '0' ) % 2 ] [ channel ];
		int32_t from = at [ 2 ] >= 'a' ? at [ 2 ] - 'a' + 10 : at [ 2 ] - '0';
		int32_t to = at [ 3 ] >= 'a' ? at [ 3 ] - 'a' + 10 : at [ 3 ] - '0';
		int32_t step = from <= to ? 1 : -1;

		for ( int32_t bit = from; bit != to + step; bit += step )
			bits.put ( static_cast < uint32_t > ( value ) >> bit & 1u, 1 );

	}

}

int32_t image::bright_widen ( int32_t value, int32_t bits, bool below ) {

	if ( !below ) {

		if ( bits >= 15 || value == 0 )
			return value;

		return value == ( 1 << bits ) - 1 ? 65535 : ( ( value << 16 ) + 32768 ) >> bits;

	}

	if ( bits >= 16 || value == 0 )
		return value;

	int32_t size = stock::abs ( value );
	int32_t wide = size >= ( 1 << ( bits - 1 ) ) - 1 ? 32767 : ( ( size << 15 ) + 16384 ) >> ( bits - 1 );

	return value < 0 ? -wide : wide;

}

int32_t image::bright_finish ( int32_t value, bool below ) {

	if ( !below )
		return value * 31 >> 6;

	return value < 0 ? -( -value * 31 >> 5 ) : value * 31 >> 5;

}

int32_t image::bright_narrow ( float value, int32_t bits, bool below ) {

	if ( !below ) {

		float wide = value * 64.0f / 31.0f;

		return stock::clamp ( static_cast < int32_t > ( bits >= 15 ? wide + 0.5f : wide * static_cast < float > ( 1 << bits ) / 65536.0f ), 0, bits >= 16 ? 65535 : ( 1 << bits ) - 1 );

	}

	float wide = stock::abs ( value ) * 32.0f / 31.0f;
	int32_t size = stock::clamp ( static_cast < int32_t > ( bits >= 16 ? wide + 0.5f : wide * static_cast < float > ( 1 << ( bits - 1 ) ) / 32768.0f ), 0, ( 1 << ( bits - 1 ) ) - 1 );

	return value < 0.0f ? -size : size;

}

int32_t image::bright_level ( uint16_t half, bool below ) {

	int32_t size = half & 32767;

	size = size > 31744 ? 0 : stock::min ( size, BRIGHT_TOP );

	if ( ( half & 32768 ) == 0 )
		return size;

	return below ? -size : 0;

}

float image::bright_pick ( const block_points& points, const int32_t ends [ 2 ] [ 3 ], const bright_shape& shape, bool below, uint8_t* picks ) {

	float table [ 16 ] [ 3 ];
	float error = 0.0f;
	int32_t bits = shape.parts == 1 ? 4 : 3;

	for ( int32_t k = 0; k < 1 << bits; k++ )
		for ( int32_t c = 0; c < 3; c++ )
			table [ k ] [ c ] = static_cast < float > ( bright_finish ( ( bright_widen ( ends [ 0 ] [ c ], shape.bits, below ) * ( 64 - modes_share ( bits, k ) ) + bright_widen ( ends [ 1 ] [ c ], shape.bits, below ) * modes_share ( bits, k ) + 32 ) >> 6, below ) );

	for ( int32_t i = 0; i < points.count; i++ ) {

		float best = stock::float_infinity;

		for ( int32_t k = 0; k < 1 << bits; k++ ) {

			float away = 0.0f;

			for ( int32_t c = 0; c < 3; c++ )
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

bool image::bright_steps_fit ( const bright_shape& shape, const bright_block& block ) {

	for ( int32_t e = 1; e < shape.parts * 2 && shape.steps [ 0 ] != shape.bits; e++ ) {

		for ( int32_t c = 0; c < 3; c++ ) {

			int32_t step = block.ends [ e / 2 ] [ e % 2 ] [ c ] - block.ends [ 0 ] [ 0 ] [ c ];
			int32_t most = 1 << ( shape.steps [ c ] - 1 );

			if ( step < -most || step >= most )
				return false;

		}

	}

	return true;

}

void image::bright_flip ( const bright_shape& shape, bright_block& block ) {

	int32_t bits = shape.parts == 1 ? 4 : 3;

	for ( int32_t p = 0; p < shape.parts; p++ ) {

		if ( block.picks [ parts_first ( shape.parts, block.part, p ) ] >> ( bits - 1 ) == 0 )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			stock::swap ( block.ends [ p ] [ 0 ] [ c ], block.ends [ p ] [ 1 ] [ c ] );

		for ( int32_t i = 0; i < BLOCK_PIXELS; i++ )
			if ( parts_of ( shape.parts, block.part, i ) == p )
				block.picks [ i ] = static_cast < uint8_t > ( ( 1 << bits ) - 1 - block.picks [ i ] );

	}

}

void image::bright_try ( const float values [ BLOCK_PIXELS ] [ 3 ], int32_t which, int32_t part, bool below, bright_block& best ) {

	const bright_shape& shape = bright_shapes [ which ];
	bright_block block;
	int32_t bits = shape.parts == 1 ? 4 : 3;

	block.shape = which;
	block.part = part;

	for ( int32_t p = 0; p < shape.parts && block.error < best.error; p++ ) {

		block_points points;
		float from [ 4 ];
		float to [ 4 ];
		float least = stock::float_infinity;

		points.channels = 3;

		for ( int32_t i = 0; i < BLOCK_PIXELS; i++ ) {

			if ( parts_of ( shape.parts, part, i ) != p )
				continue;

			for ( int32_t c = 0; c < 3; c++ )
				points.values [ points.count ] [ c ] = values [ i ] [ c ];

			points.places [ points.count++ ] = i;

		}

		fitting_line ( points, from, to );

		for ( int32_t turn = 0; turn < 4; turn++ ) {

			int32_t ends [ 2 ] [ 3 ];
			uint8_t placed [ BLOCK_PIXELS ] = { };
			float shares [ BLOCK_PIXELS ];

			for ( int32_t c = 0; c < 3; c++ ) {

				ends [ 0 ] [ c ] = bright_narrow ( from [ c ], shape.bits, below );
				ends [ 1 ] [ c ] = bright_narrow ( to [ c ], shape.bits, below );

			}

			float error = bright_pick ( points, ends, shape, below, placed );

			if ( error >= least )
				break;

			least = error;
			stock::bytes_copy ( block.ends [ p ], ends, sizeof ( ends ) );

			for ( int32_t i = 0; i < points.count; i++ ) {

				block.picks [ points.places [ i ] ] = placed [ points.places [ i ] ];
				shares [ i ] = static_cast < float > ( modes_share ( bits, placed [ points.places [ i ] ] ) ) / 64.0f;

			}

			if ( error == 0.0f || !fitting_solve ( points, shares, from, to ) )
				break;

		}

		block.error += least;

	}

	if ( block.error >= best.error )
		return;

	bright_flip ( shape, block );

	if ( bright_steps_fit ( shape, block ) )
		best = block;

}

void image::bright_encode ( const uint16_t* rgba, bool below, effort care, uint8_t* out ) {

	const int32_t tries [ 3 ] = { 0, 4, 32 };
	float values [ BLOCK_PIXELS ] [ 3 ];
	float errors [ BLOCK_PARTS / 2 ];
	int32_t wanted = tries [ static_cast < int32_t > ( care ) ];
	bright_block best;

	for ( int32_t i = 0; i < BLOCK_PIXELS; i++ )
		for ( int32_t c = 0; c < 3; c++ )
			values [ i ] [ c ] = static_cast < float > ( bright_level ( rgba [ i * 4 + c ], below ) );

	best.error = stock::float_infinity;

	for ( int32_t shape = 10; shape < BRIGHT_MOST; shape++ )
		bright_try ( values, shape, 0, below, best );

	for ( int32_t part = 0; part < BLOCK_PARTS / 2 && wanted > 0; part++ ) {

		errors [ part ] = 0.0f;

		for ( int32_t p = 0; p < 2; p++ ) {

			block_points points;

			points.channels = 3;

			for ( int32_t i = 0; i < BLOCK_PIXELS; i++ ) {

				if ( parts_of ( 2, part, i ) != p )
					continue;

				for ( int32_t c = 0; c < 3; c++ )
					points.values [ points.count ] [ c ] = values [ i ] [ c ];

				points.count++;

			}

			errors [ part ] += fitting_spread ( points );

		}

	}

	for ( int32_t k = 0; k < wanted && best.error > 0.0f; k++ ) {

		int32_t part = 0;

		for ( int32_t which = 1; which < BLOCK_PARTS / 2; which++ )
			if ( errors [ which ] < errors [ part ] )
				part = which;

		errors [ part ] = stock::float_infinity;

		for ( int32_t shape = 0; shape < 10; shape++ )
			bright_try ( values, shape, part, below, best );

	}

	const bright_shape& shape = bright_shapes [ best.shape ];
	laid_bits bits;

	for ( int32_t e = 1; e < shape.parts * 2 && shape.steps [ 0 ] != shape.bits; e++ )
		for ( int32_t c = 0; c < 3; c++ )
			best.ends [ e / 2 ] [ e % 2 ] [ c ] -= best.ends [ 0 ] [ 0 ] [ c ];

	bits.put ( static_cast < uint32_t > ( shape.tag ), shape.tag_bits );
	bright_fields ( shape, bits, best.ends );
	bits.put ( static_cast < uint32_t > ( best.part ), shape.parts == 1 ? 0 : 5 );

	for ( int32_t i = 0; i < BLOCK_PIXELS; i++ )
		bits.put ( best.picks [ i ], ( shape.parts == 1 ? 4 : 3 ) - ( i == parts_first ( shape.parts, best.part, parts_of ( shape.parts, best.part, i ) ) ? 1 : 0 ) );

	bits.close ( out );

}