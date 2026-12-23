#include "films/vp8/drawing/drawing.h"
#include "image/webp/guessing/guessing.h"
#include "image/webp/softening/softening.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

constinit const int16_t films::vp8_plain_taps [ MOTION_WHOLE ] [ MOTION_TAPS ] = { { 0, 0, 128, 0, 0, 0 }, { 0, 0, 112, 16, 0, 0 }, { 0, 0, 96, 32, 0, 0 }, { 0, 0, 80, 48, 0, 0 }, { 0, 0, 64, 64, 0, 0 }, { 0, 0, 48, 80, 0, 0 }, { 0, 0, 32, 96, 0, 0 }, { 0, 0, 16, 112, 0, 0 } };

void films::vp8_square_draw ( vp8_decoder& of, int32_t x, int32_t y ) {

	image::webp_frame& frame = of.frame;
	int32_t at = y * frame.across + x;
	const vp8_square& square = of.squares [ at ];
	const int16_t* values = of.values.data ( ) + static_cast < int64_t > ( at ) * VP8_VALUES;

	if ( square.from == vp8_source::INSIDE ) {

		image::webp_draw_luma ( frame, x, y, square.luma, square.modes, values );
		image::webp_draw_chroma ( frame.planes [ 1 ], x, y, square.chroma, values + 16 * 16 );
		image::webp_draw_chroma ( frame.planes [ 2 ], x, y, square.chroma, values + 20 * 16 );

		return;

	}

	vp8_square_guess ( of, square, x, y );

	for ( int32_t i = 0; i < 24 && !square.empty; i++ ) {

		image::webp_plane& into = frame.planes [ i < 16 ? 0 : i < 20 ? 1 : 2 ];
		uint8_t* to = i < 16 ? into.place ( x * 16 + i % 4 * 4, y * 16 + i / 4 * 4 ) : into.place ( x * 8 + i % 2 * 4, y * 8 + i % 4 / 2 * 4 );

		image::webp_add_block ( values + i * 16, to, into.stride );

	}

}

void films::vp8_square_guess ( vp8_decoder& of, const vp8_square& from, int32_t x, int32_t y ) {

	const image::webp_plane* before = of.buffers [ of.slots [ static_cast < int32_t > ( from.from ) - 1 ] ];
	bool plain = of.head.kind > 0;
	bool whole = of.head.kind == VP8_KINDS_MOST;
	int32_t side = !from.pieces ? 16 : from.small ? 4 : 8;
	int32_t half = from.pieces ? 4 : 8;

	for ( int32_t row = 0; row < 16; row += side ) {

		for ( int32_t column = 0; column < 16; column += side ) {

			image::webp_plane& into = of.frame.planes [ 0 ];

			vp8_predict ( before [ 0 ], x * 16 + column, y * 16 + row, side, from.moves [ row + column / 4 ], plain, into.place ( x * 16 + column, y * 16 + row ), into.stride );

		}

	}

	for ( int32_t i = 0; i < ( from.pieces ? 4 : 1 ); i++ ) {

		int32_t left = x * 8 + i % 2 * 4;
		int32_t top = y * 8 + i / 2 * 4;
		vp8_move by = vp8_chroma_move ( from, i / 2 * 8 + i % 2 * 2, whole );

		for ( int32_t plane = 1; plane < 3; plane++ )
			vp8_predict ( before [ plane ], left, top, half, by, plain, of.frame.planes [ plane ].place ( left, top ), of.frame.planes [ plane ].stride );

	}

}

films::vp8_move films::vp8_chroma_move ( const vp8_square& from, int32_t block, bool whole ) {

	vp8_move sum;

	for ( int32_t i = 0; i < 4; i++ ) {

		const vp8_move& one = from.moves [ block + i / 2 * 4 + i % 2 ];

		sum.row += one.row;
		sum.column += one.column;

	}

	sum.row = ( sum.row + ( sum.row < 0 ? -4 : 4 ) ) / 8;
	sum.column = ( sum.column + ( sum.column < 0 ? -4 : 4 ) ) / 8;

	return whole ? vp8_move { sum.row & ~7, sum.column & ~7 } : sum;

}

void films::vp8_predict ( const image::webp_plane& from, int32_t x, int32_t y, int32_t side, const vp8_move& by, bool plain, uint8_t* to, int32_t stride ) {

	const int16_t ( *taps ) [ MOTION_TAPS ] = plain ? vp8_plain_taps : video::motion_taps;
	int32_t left = x + ( by.column >> 3 );
	int32_t top = y + ( by.row >> 3 );
	int32_t wide = by.column & 7;
	int32_t high = by.row & 7;
	int32_t step = from.stride;
	const uint8_t* at = nullptr;
	uint8_t near [ VP8_REACH * VP8_REACH ];
	uint8_t held [ VP8_REACH * 16 ];

	if ( left >= VP8_REACH_BEFORE && top >= VP8_REACH_BEFORE && left + side + VP8_REACH_AFTER <= from.width && top + side + VP8_REACH_AFTER <= from.height ) {

		at = from.place ( left, top );

	} else {

		for ( int32_t r = 0; r < side + MOTION_TAPS - 1; r++ ) {

			const uint8_t* line = from.place ( 0, stock::clamp ( top - VP8_REACH_BEFORE + r, 0, from.height - 1 ) );

			for ( int32_t c = 0; c < side + MOTION_TAPS - 1; c++ )
				near [ r * VP8_REACH + c ] = line [ stock::clamp ( left - VP8_REACH_BEFORE + c, 0, from.width - 1 ) ];

		}

		at = near + VP8_REACH_BEFORE * VP8_REACH + VP8_REACH_BEFORE;
		step = VP8_REACH;

	}

	if ( wide == 0 && high == 0 ) {

		for ( int32_t r = 0; r < side; r++ )
			stock::bytes_copy ( to + r * stride, at + r * step, side );

		return;

	}

	if ( high == 0 ) {

		vp8_sift ( at, 1, step, side, side, taps [ wide ], to, stride );
		return;

	}

	if ( wide == 0 ) {

		vp8_sift ( at, step, step, side, side, taps [ high ], to, stride );
		return;

	}

	vp8_sift ( at - VP8_REACH_BEFORE * step, 1, step, side, side + MOTION_TAPS - 1, taps [ wide ], held, 16 );
	vp8_sift ( held + VP8_REACH_BEFORE * 16, 16, 16, side, side, taps [ high ], to, stride );

}

void films::vp8_sift ( const uint8_t* from, int32_t along, int32_t stride, int32_t width, int32_t height, const int16_t* taps, uint8_t* to, int32_t to_stride ) {

	for ( int32_t r = 0; r < height; r++, from += stride, to += to_stride ) {

		for ( int32_t c = 0; c < width; c++ ) {

			const uint8_t* at = from + c;
			int32_t sum = at [ -2 * along ] * taps [ 0 ] + at [ -along ] * taps [ 1 ] + at [ 0 ] * taps [ 2 ] + at [ along ] * taps [ 3 ] + at [ 2 * along ] * taps [ 4 ] + at [ 3 * along ] * taps [ 5 ];

			to [ c ] = static_cast < uint8_t > ( stock::clamp ( ( sum + 64 ) >> 7, 0, 255 ) );

		}

	}

}

void films::vp8_square_soften ( vp8_decoder& of, int32_t x, int32_t y ) {

	image::webp_frame& frame = of.frame;
	int32_t at = y * frame.across + x;
	const vp8_square& square = of.squares [ at ];
	int32_t level = vp8_soften_level ( of, square, of.segments [ at ] );
	image::webp_limits limits = image::webp_limits_at ( level, frame.sharpness );
	bool split = square.pieces || square.luma == image::webp_mode::SPLIT;

	if ( level == 0 )
		return;

	if ( !of.head.key )
		limits.busy = level >= 40 ? 3 : level >= 20 ? 2 : level >= 15 ? 1 : 0;

	for ( int32_t plane = 0; plane < ( frame.simple ? 1 : 3 ); plane++ )
		image::webp_soften_edges ( frame.planes [ plane ], x, y, plane == 0 ? 16 : 8, limits, frame.simple, split || !square.empty );

}

int32_t films::vp8_soften_level ( const vp8_decoder& of, const vp8_square& square, int32_t segment ) {

	const image::webp_frame& frame = of.frame;
	int32_t level = frame.level;

	if ( frame.segmented )
		level = stock::clamp ( frame.segments [ segment ].level + ( frame.segment_exact ? 0 : level ), 0, 63 );

	if ( !of.soften_apart )
		return level;

	level += of.source_changes [ static_cast < int32_t > ( square.from ) ];

	if ( square.from != vp8_source::INSIDE )
		level += of.way_changes [ square.pieces ? 3 : square.still ? 1 : 2 ];
	else if ( square.luma == image::webp_mode::SPLIT )
		level += of.way_changes [ 0 ];

	return stock::clamp ( level, 0, 63 );

}