#include "image/blocks/astc/squares/squares.h"
#include "image/blocks/astc/texels/texels.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

constinit const image::square_form image::square_forms [ SQUARES_FORMS ] = {
	{ 1, 1, 3, 5 },
	{ 1, 1, 3, 8 },
	{ 1, 1, 3, 7 },
	{ 1, 1, 3, 9 },
	{ 1, 2, 3, 2 },
	{ 1, 2, 3, 3 },
	{ 2, 1, 3, 3 },
	{ 2, 1, 3, 2 },
	{ 2, 1, 3, 4 },
	{ 2, 1, 3, 5 },
	{ 1, 1, 4, 5 },
	{ 1, 1, 4, 7 },
	{ 1, 2, 4, 2 },
	{ 1, 2, 4, 1 },
	{ 2, 1, 4, 2 },
	{ 2, 1, 4, 1 }
};

image::square_shapes::square_shapes ( bool wanted ) {

	for ( int32_t s = 0; wanted && s < SQUARES_SHAPES; s++ )
		for ( int32_t i = 0; i < BLOCK_PIXELS; i++ )
			halves [ s ] = static_cast < uint16_t > ( halves [ s ] | astc_part ( s, i % 4, i / 4, 2, true ) << i );

}

int32_t image::squares_levels ( const astc_range& range ) {

	return ( range.trits ? 3 : range.quints ? 5 : 1 ) << range.bits;

}

uint8_t image::squares_code ( const astc_range& range, int32_t place ) {

	int32_t digits = range.trits ? 3 : range.quints ? 5 : 1;

	if ( digits == 1 || range.bits == 0 )
		return static_cast < uint8_t > ( place );

	int32_t last = squares_levels ( range ) - 1;
	bool upper = place > last / 2;
	int32_t from_edge = upper ? last - place : place;

	return static_cast < uint8_t > ( from_edge % digits << range.bits | from_edge / digits << 1 | ( upper ? 1 : 0 ) );

}

int32_t image::squares_color ( int32_t range, int32_t place ) {

	return astc_color_widen ( astc_color_ranges [ range ], squares_code ( astc_color_ranges [ range ], place ) );

}

int32_t image::squares_weight ( int32_t weights, int32_t place ) {

	return astc_weight_widen ( astc_weight_ranges [ weights ], squares_code ( astc_weight_ranges [ weights ], place ) );

}

int32_t image::squares_color_range ( const square_form& form ) {

	int32_t room = 128 - ( form.parts == 2 ? 29 : 17 ) - ( form.planes == 2 ? 2 : 0 ) - astc_integers_bits ( astc_weight_ranges [ form.weights ], BLOCK_PIXELS * form.planes );
	int32_t range = 0;

	while ( astc_integers_bits ( astc_color_ranges [ range ], form.parts * form.channels * 2 ) > room )
		range++;

	return range;

}

float image::squares_pick ( const block_points& points, const int32_t ends [ 2 ] [ 4 ], int32_t weights, int32_t* picks ) {

	float table [ 32 ] [ 4 ];
	float error = 0.0f;
	int32_t levels = squares_levels ( astc_weight_ranges [ weights ] );

	for ( int32_t k = 0; k < levels; k++ )
		for ( int32_t c = 0; c < points.channels; c++ )
			table [ k ] [ c ] = static_cast < float > ( astc_mix ( ends [ 0 ] [ c ], ends [ 1 ] [ c ], squares_weight ( weights, k ), c, false, astc_finish::LINEAR ) );

	for ( int32_t i = 0; i < points.count; i++ ) {

		float best = stock::float_infinity;

		for ( int32_t k = 0; k < levels; k++ ) {

			float away = 0.0f;

			for ( int32_t c = 0; c < points.channels; c++ )
				away += ( points.values [ i ] [ c ] - table [ k ] [ c ] ) * ( points.values [ i ] [ c ] - table [ k ] [ c ] );

			if ( away < best ) {

				best = away;
				picks [ points.places [ i ] ] = k;

			}

		}

		error += best;

	}

	return error;

}

float image::squares_fit ( const block_points& points, const int32_t* channels, square_block& block, int32_t part, int32_t plane ) {

	float line [ 2 ] [ 4 ];
	float best = stock::float_infinity;
	float last = static_cast < float > ( squares_levels ( astc_color_ranges [ block.range ] ) - 1 );

	fitting_line ( points, line [ 0 ], line [ 1 ] );

	for ( int32_t turn = 0; turn < 4; turn++ ) {

		int32_t places [ 2 ] [ 4 ];
		int32_t ends [ 2 ] [ 4 ];
		int32_t picks [ BLOCK_PIXELS ] = { };
		float shares [ BLOCK_PIXELS ];

		for ( int32_t end = 0; end < 2; end++ ) {

			for ( int32_t c = 0; c < points.channels; c++ ) {

				places [ end ] [ c ] = static_cast < int32_t > ( stock::clamp ( line [ end ] [ c ] / 255.0f, 0.0f, 1.0f ) * last + 0.5f );
				ends [ end ] [ c ] = squares_color ( block.range, places [ end ] [ c ] );

			}

		}

		float error = squares_pick ( points, ends, block.form.weights, picks );

		if ( error >= best )
			break;

		best = error;

		for ( int32_t end = 0; end < 2; end++ )
			for ( int32_t c = 0; c < points.channels; c++ )
				block.ends [ part ] [ end ] [ channels [ c ] ] = places [ end ] [ c ];

		for ( int32_t i = 0; i < points.count; i++ ) {

			int32_t pick = picks [ points.places [ i ] ];

			block.picks [ plane ] [ points.places [ i ] ] = pick;
			shares [ i ] = static_cast < float > ( squares_weight ( block.form.weights, pick ) ) / 64.0f;

		}

		if ( error == 0.0f || !fitting_solve ( points, shares, line [ 0 ], line [ 1 ] ) )
			break;

	}

	return best;

}

void image::squares_try ( const uint8_t* rgba, const square_shapes& shapes, const square_form& form, int32_t shape, int32_t second, square_block& best ) {

	square_block block;

	block.form = form;
	block.shape = shape;
	block.second = second;
	block.range = squares_color_range ( form );

	for ( int32_t k = 0; k < form.parts * form.planes && block.error < best.error; k++ ) {

		block_points points;
		int32_t part = form.parts == 2 ? k : 0;
		int32_t plane = form.planes == 2 ? k : 0;
		int32_t channels [ 4 ] = { };

		points.channels = 0;

		for ( int32_t c = 0; c < form.channels; c++ )
			if ( form.planes == 1 || ( c == second ) == ( plane == 1 ) )
				channels [ points.channels++ ] = c;

		for ( int32_t i = 0; i < BLOCK_PIXELS; i++ ) {

			if ( form.parts == 2 && ( shapes.halves [ shape ] >> i & 1 ) != part )
				continue;

			for ( int32_t c = 0; c < points.channels; c++ )
				points.values [ points.count ] [ c ] = rgba [ i * 4 + channels [ c ] ];

			points.places [ points.count++ ] = i;

		}

		block.error += squares_fit ( points, channels, block, part, plane );

	}

	if ( block.error < best.error )
		best = block;

}

int32_t image::squares_rank ( const uint8_t* rgba, const square_shapes& shapes, int32_t channels, int32_t wanted, int32_t* order ) {

	block_points all;
	float from [ 4 ];
	float to [ 4 ];
	uint32_t split = 0;
	int32_t near [ SQUARES_NEAR ];
	int32_t away [ SQUARES_NEAR ];
	float errors [ SQUARES_NEAR ];
	int32_t count = 0;

	all.channels = channels;
	all.count = BLOCK_PIXELS;

	for ( int32_t i = 0; i < BLOCK_PIXELS; i++ )
		for ( int32_t c = 0; c < channels; c++ )
			all.values [ i ] [ c ] = rgba [ i * 4 + c ];

	fitting_line ( all, from, to );

	for ( int32_t i = 0; i < BLOCK_PIXELS; i++ ) {

		float along = 0.0f;

		for ( int32_t c = 0; c < channels; c++ )
			along += ( all.values [ i ] [ c ] - ( from [ c ] + to [ c ] ) * 0.5f ) * ( to [ c ] - from [ c ] );

		split |= along > 0.0f ? 1u << i : 0u;

	}

	for ( int32_t s = 0; s < SQUARES_SHAPES; s++ ) {

		uint32_t mask = shapes.halves [ s ];
		int32_t apart = __builtin_popcount ( mask ^ split );
		int32_t at = count;

		if ( mask == 0 || mask == 0xffff )
			continue;

		apart = stock::min ( apart, BLOCK_PIXELS - apart );

		while ( at > 0 && away [ at - 1 ] > apart )
			at--;

		if ( at == SQUARES_NEAR )
			continue;

		count = stock::min ( count + 1, SQUARES_NEAR );

		for ( int32_t k = count - 1; k > at; k-- ) {

			near [ k ] = near [ k - 1 ];
			away [ k ] = away [ k - 1 ];

		}

		near [ at ] = s;
		away [ at ] = apart;

	}

	for ( int32_t k = 0; k < count; k++ ) {

		block_points sides [ 2 ];

		for ( int32_t i = 0; i < BLOCK_PIXELS; i++ ) {

			block_points& side = sides [ shapes.halves [ near [ k ] ] >> i & 1 ];

			stock::bytes_copy ( side.values [ side.count++ ], all.values [ i ], sizeof ( all.values [ i ] ) );

		}

		sides [ 0 ].channels = channels;
		sides [ 1 ].channels = channels;
		errors [ k ] = fitting_spread ( sides [ 0 ] ) + fitting_spread ( sides [ 1 ] );

	}

	wanted = stock::min ( wanted, count );

	for ( int32_t k = 0; k < wanted; k++ ) {

		int32_t least = 0;

		for ( int32_t i = 1; i < count; i++ )
			if ( errors [ i ] < errors [ least ] )
				least = i;

		order [ k ] = near [ least ];
		errors [ least ] = stock::float_infinity;

	}

	return wanted;

}

uint32_t image::squares_digits ( const astc_range& range, const uint8_t* digits ) {

	int32_t count = range.trits ? 5 : 3;

	for ( uint32_t packed = 0; packed < 256; packed++ ) {

		uint8_t read [ 5 ] = { };

		if ( range.trits )
			astc_trits ( packed, read );
		else
			astc_quints ( packed, read );

		if ( stock::bytes_equal ( read, digits, count ) )
			return packed;

	}

	return 0;

}

void image::squares_integers ( laid_bits& into, const astc_range& range, const uint8_t* values, int32_t count ) {

	const int32_t trit_bits [ 5 ] = { 2, 2, 1, 2, 1 };
	const int32_t quint_bits [ 3 ] = { 3, 2, 2 };
	int32_t group = range.trits ? 5 : range.quints ? 3 : 1;
	int32_t end = into.at + astc_integers_bits ( range, count );

	for ( int32_t first = 0; first < count; first += group ) {

		uint8_t digits [ 5 ] = { };

		for ( int32_t i = 0; i < group && first + i < count; i++ )
			digits [ i ] = static_cast < uint8_t > ( values [ first + i ] >> range.bits );

		uint32_t packed = group > 1 ? squares_digits ( range, digits ) : 0;

		for ( int32_t i = 0; i < group && first + i < count; i++ ) {

			int32_t wide = range.trits ? trit_bits [ i ] : range.quints ? quint_bits [ i ] : 0;

			into.put ( values [ first + i ], range.bits );
			into.put ( packed, stock::min ( wide, end - into.at ) );
			packed >>= wide;

		}

	}

}

void image::squares_write ( square_block& block, uint8_t* out ) {

	const square_form& form = block.form;
	const astc_range& weights = astc_weight_ranges [ form.weights ];
	const astc_range& colors = astc_color_ranges [ block.range ];
	int32_t top = squares_levels ( weights ) - 1;
	uint8_t values [ ASTC_COLOR_VALUES_MOST ];
	uint8_t picks [ BLOCK_PIXELS * 2 ];
	uint8_t last [ 16 ];
	int32_t count = 0;
	laid_bits bits;
	laid_bits behind;

	for ( int32_t part = 0; part < form.parts; part++ ) {

		int32_t ( &ends ) [ 2 ] [ 4 ] = block.ends [ part ];
		int32_t rise = 0;

		for ( int32_t c = 0; c < 3; c++ )
			rise += squares_color ( block.range, ends [ 1 ] [ c ] ) - squares_color ( block.range, ends [ 0 ] [ c ] );

		for ( int32_t c = 0; c < form.channels; c++ ) {

			if ( rise < 0 )
				stock::swap ( ends [ 0 ] [ c ], ends [ 1 ] [ c ] );

			values [ count++ ] = squares_code ( colors, ends [ 0 ] [ c ] );
			values [ count++ ] = squares_code ( colors, ends [ 1 ] [ c ] );

		}

		for ( int32_t i = 0; i < BLOCK_PIXELS && rise < 0; i++ )
			if ( form.parts == 1 || astc_part ( block.shape, i % 4, i / 4, 2, true ) == part )
				for ( int32_t plane = 0; plane < form.planes; plane++ )
					block.picks [ plane ] [ i ] = top - block.picks [ plane ] [ i ];

	}

	for ( int32_t i = 0; i < BLOCK_PIXELS * form.planes; i++ )
		picks [ i ] = squares_code ( weights, block.picks [ i % form.planes ] [ i / form.planes ] );

	uint32_t choice = static_cast < uint32_t > ( form.weights % 6 + 2 );

	bits.put ( choice >> 1 | ( choice & 1 ) << 4 | 2 << 5 | ( form.weights >= 6 ? 1u << 9 : 0u ) | ( form.planes == 2 ? 1u << 10 : 0u ), 11 );
	bits.put ( static_cast < uint32_t > ( form.parts - 1 ), 2 );

	if ( form.parts == 2 ) {

		bits.put ( static_cast < uint32_t > ( block.shape ), 10 );
		bits.put ( 0, 2 );

	}

	bits.put ( form.channels == 4 ? 12 : 8, 4 );
	squares_integers ( bits, colors, values, count );
	squares_integers ( behind, weights, picks, BLOCK_PIXELS * form.planes );

	if ( form.planes == 2 ) {

		bits.at = 126 - behind.at;
		bits.put ( static_cast < uint32_t > ( block.second ), 2 );

	}

	bits.close ( out );
	behind.close ( last );

	for ( int32_t i = 0; i < 16; i++ )
		out [ i ] = static_cast < uint8_t > ( out [ i ] | __builtin_bitreverse8 ( last [ 15 - i ] ) );

}

void image::squares_encode ( const uint8_t* rgba, const square_shapes& shapes, effort care, uint8_t* out ) {

	const int32_t tries [ 3 ] = { 1, 4, SQUARES_NEAR };
	const float enough [ 3 ] = { 192.0f, 24.0f, 0.0f };
	float fine = enough [ static_cast < int32_t > ( care ) ];
	bool flat = true;
	bool solid = true;
	int32_t order [ SQUARES_NEAR ];
	int32_t ranked = 0;
	square_block best;

	for ( int32_t i = 0; i < BLOCK_PIXELS; i++ ) {

		flat = flat && stock::bytes_equal ( rgba, rgba + i * 4, 4 );
		solid = solid && rgba [ i * 4 + 3 ] == 255;

	}

	if ( flat ) {

		const uint8_t everywhere [ 8 ] = { 0xfc, 0xfd, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff };

		stock::bytes_copy ( out, everywhere, 8 );

		for ( int32_t c = 0; c < 8; c++ )
			out [ 8 + c ] = rgba [ c / 2 ];

		return;

	}

	best.error = stock::float_infinity;

	for ( const square_form& form : square_forms ) {

		if ( form.channels != ( solid ? 3 : 4 ) || best.error <= fine )
			continue;

		if ( form.parts == 2 && ranked == 0 )
			ranked = squares_rank ( rgba, shapes, form.channels, tries [ static_cast < int32_t > ( care ) ], order );

		int32_t count = form.parts == 2 ? ranked : form.planes == 2 ? form.channels : 1;

		for ( int32_t k = 0; k < count; k++ )
			squares_try ( rgba, shapes, form, form.parts == 2 ? order [ k ] : 0, k, best );

	}

	squares_write ( best, out );

}