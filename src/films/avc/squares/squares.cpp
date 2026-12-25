#include "films/avc/squares/squares.h"
#include "films/avc/asking/asking.h"
#include "films/avc/beside/beside.h"
#include "films/avc/bits/bits.h"
#include "films/avc/chances/chances.h"
#include "films/avc/drawing/drawing.h"
#include "films/avc/levels/levels.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

constexpr uint8_t films::avc_ways [ 9 ] [ 2 ] = { { 1, 1 }, { 2, 2 }, { 1, 2 }, { 2, 1 }, { 1, 3 }, { 2, 3 }, { 3, 1 }, { 3, 2 }, { 3, 3 } };

constexpr films::avc_split films::avc_splits [ 2 ] [ 13 ] = {

	{ { 1, 8, 8 }, { 1, 8, 4 }, { 1, 4, 8 }, { 1, 4, 4 }, { }, { }, { }, { }, { }, { }, { }, { }, { } },
	{ { 0, 4, 4 }, { 1, 8, 8 }, { 2, 8, 8 }, { 3, 8, 8 }, { 1, 8, 4 }, { 1, 4, 8 }, { 2, 8, 4 }, { 2, 4, 8 }, { 3, 8, 4 }, { 3, 4, 8 }, { 1, 4, 4 }, { 2, 4, 4 }, { 3, 4, 4 } }

};

bool films::avc_square::inside ( ) const {

	return kind != avc_kind::MOVED;

}

int32_t films::avc_group_at ( const avc_decoder& of, int32_t place ) {

	if ( of.look.groups < 2 )
		return 0;

	if ( of.now.frames_only || of.mixed || of.parts != AVC_BOTH )
		return of.groups [ place ];

	return of.groups [ place / of.now.across / 2 * of.now.across + place % of.now.across ];

}

int32_t films::avc_place_next ( const avc_decoder& of, int32_t place, int32_t count ) {

	int32_t group = avc_group_at ( of, place );
	int32_t next = place + 1;

	while ( next < count && avc_group_at ( of, next ) != group )
		next++;

	return next;

}

void films::avc_slice_walk ( avc_decoder& of, int32_t slice, const avc_bits& bits ) {

	avc_walk in;

	in.bits = bits;
	in.slice = slice;
	in.rules = of.slices [ slice ];
	in.quant = in.rules->head.quant;

	int32_t lows = of.mixed ? 2 : 1;
	int32_t count = of.now.across * of.rows / lows;

	if ( of.look.by_chance ) {

		avc_chances_begin ( in.chances, in.rules->head.chance_set, in.quant );
		avc_chances_open ( in.chances, in.bits );

	}

	for ( int32_t place = in.rules->head.first; place < count && !in.ended; place = avc_place_next ( of, place, count ) ) {

		for ( int32_t low = 0; low < lows; low++ ) {

			if ( !avc_square_place ( of, in, place, low ) ) {

				of.cut++;
				return;

			}

			if ( !avc_square_step ( of, in ) ) {

				in.square->slice = -1;
				of.cut++;
				return;

			}

			of.done++;

		}

		if ( of.look.by_chance ) {

			of.reached = avc_chances_place ( in.chances );
			of.slack = static_cast < int32_t > ( in.chances.range ) - static_cast < int32_t > ( in.chances.value >> 55 );

		} else if ( in.skips < 1 )
			of.reached = in.bits.at;

	}

	if ( !in.ended )
		of.cut++;

}

bool films::avc_square_place ( avc_decoder& of, avc_walk& in, int32_t place, int32_t low ) {

	int32_t across = of.now.across;

	in.x = place % across;
	in.y = of.mixed ? place / across * 2 + low : place / across;
	in.at = of.first + in.y * across + in.x;
	in.square = &of.squares [ in.at ];
	in.steps = &of.steps [ in.at ];

	if ( in.square->slice >= 0 )
		return false;

	*in.square = avc_square { };
	in.square->slice = in.slice;
	stock::bytes_fill ( in.square->refs, -1, sizeof ( in.square->refs ) );
	stock::bytes_fill ( in.square->modes, 2, sizeof ( in.square->modes ) );

	if ( of.look.by_chance )
		*in.steps = avc_steps { };

	avc_beside_find ( of, in );

	if ( !of.mixed )
		in.field = of.parts != AVC_BOTH;
	else if ( low == 0 ) {

		int32_t from = in.beside [ AVC_LEFT ] >= 0 ? in.beside [ AVC_LEFT ] : in.beside [ AVC_ABOVE ];

		in.field = from >= 0 && of.squares [ from ].field;
		in.field_known = false;
		in.peeked = false;

	}

	in.square->field = in.field;

	return true;

}

void films::avc_square_peek ( avc_decoder& of, avc_walk& in ) {

	int32_t across = of.now.across;

	in.square->skipped = true;
	in.y++;
	in.at += across;
	in.peeked = true;
	in.peeked_skip = avc_skip_ask ( of, in );

	if ( !in.peeked_skip ) {

		in.field = avc_field_ask ( of, in );
		in.field_known = true;

	}

	in.y--;
	in.at -= across;
	in.square->field = in.field;

}

bool films::avc_square_skips ( avc_decoder& of, avc_walk& in ) {

	bool top = of.mixed && ( in.y & 1 ) == 0;

	if ( in.rules->head.kind == avc_slice_kind::I )
		return false;

	if ( of.look.by_chance ) {

		if ( in.peeked ) {

			in.peeked = false;

			return in.peeked_skip;

		}

		if ( !avc_skip_ask ( of, in ) )
			return false;

		if ( top )
			avc_square_peek ( of, in );

		return true;

	}

	if ( in.skips < 0 )
		in.skips = avc_number ( in.bits );

	if ( in.skips == 0 ) {

		in.skips = -1;

		return false;

	}

	if ( --in.skips > 0 )
		return true;

	if ( !avc_more ( in.bits ) )
		in.ended = true;
	else if ( top ) {

		in.field = avc_look ( in.bits, 1 ) != 0;
		in.square->field = in.field;

	}

	return true;

}

void films::avc_square_skip ( avc_decoder& of, avc_walk& in ) {

	in.square->skipped = true;
	in.stepped = false;

	if ( in.rules->head.kind == avc_slice_kind::B ) {

		in.square->guessed_whole = true;
		avc_guess_whole ( of, in, 15 );

	} else
		avc_skip_move ( of, in );

}

bool films::avc_square_step ( avc_decoder& of, avc_walk& in ) {

	bool low = of.mixed && ( in.y & 1 ) != 0;

	if ( avc_square_skips ( of, in ) )
		avc_square_skip ( of, in );
	else {

		if ( of.mixed && !in.field_known ) {

			in.field = avc_field_ask ( of, in );
			in.field_known = true;
			in.square->field = in.field;

		}

		avc_square_read ( of, in );

		if ( !of.look.by_chance )
			in.ended = !avc_more ( in.bits );

	}

	in.damaged = in.damaged || in.bits.over || in.chances.over;

	if ( in.damaged )
		return false;

	avc_square_settle ( of, in );

	if ( of.look.by_chance && ( !of.mixed || low ) )
		in.ended = avc_chances_last ( in.chances );

	return true;

}

void films::avc_square_read ( avc_decoder& of, avc_walk& in ) {

	avc_square& square = *in.square;
	int32_t kind = avc_kind_ask ( of, in );
	bool both = in.rules->head.kind == avc_slice_kind::B;
	bool colored = of.now.chroma == 1 || of.now.chroma == 2;
	bool wide = of.look.wide;

	if ( in.damaged )
		return;

	if ( kind == AVC_KIND_INSIDE + AVC_KIND_PLAIN ) {

		avc_square_plain ( of, in );
		return;

	}

	if ( kind > AVC_KIND_INSIDE ) {

		int32_t made = kind - AVC_KIND_INSIDE - 1;

		square.kind = avc_kind::INSIDE_16;
		square.whole_mode = static_cast < uint8_t > ( made & 3 );
		square.pattern = static_cast < uint8_t > ( ( ( made >> 2 ) % 3 ) * 16 + ( made >= 12 ? 15 : 0 ) );
		in.damaged = in.damaged || ( !colored && square.pattern > 15 );

	} else if ( kind == AVC_KIND_INSIDE ) {

		square.kind = avc_kind::INSIDE_4;

		if ( wide && avc_wide_ask ( of, in ) ) {

			square.wide = true;
			square.kind = avc_kind::INSIDE_8;

		}

		avc_square_modes ( of, in );

	} else if ( both && kind == 0 ) {

		square.guessed_whole = true;
		avc_guess_whole ( of, in, 15 );
		wide = wide && of.now.coarse;

	} else if ( kind == ( both ? 22 : 3 ) || ( !both && kind == 4 ) )
		wide = avc_square_parts ( of, in, kind == 4 ) && wide;
	else
		avc_square_whole ( of, in, kind );

	if ( square.inside ( ) && colored )
		square.chroma_mode = static_cast < uint8_t > ( avc_chroma_mode_ask ( of, in ) );

	if ( square.inside ( ) && !in.damaged && !avc_modes_open ( of, in ) ) {

		in.damaged = true;
		return;

	}

	if ( square.kind != avc_kind::INSIDE_16 ) {

		square.pattern = static_cast < uint8_t > ( avc_pattern_ask ( of, in ) );

		if ( !square.inside ( ) && wide && ( square.pattern & 15 ) != 0 )
			square.wide = avc_wide_ask ( of, in );

	}

	if ( square.pattern == 0 && square.kind != avc_kind::INSIDE_16 ) {

		in.stepped = false;
		return;

	}

	if ( in.damaged || !avc_quant_ask ( of, in ) ) {

		in.damaged = true;
		return;

	}

	avc_levels_read ( of, in );

}

void films::avc_square_plain ( avc_decoder& of, avc_walk& in ) {

	avc_square& square = *in.square;
	int32_t colors = of.now.chroma == 0 ? 0 : of.chroma_wide * of.chroma_high;
	int32_t count = AVC_LUMA_VALUES + 2 * colors;
	int32_t place = of.values.count ( );

	if ( of.look.by_chance )
		in.bits.at = avc_chances_place ( in.chances );

	avc_even ( in.bits );
	of.values.resize ( place + count );

	for ( int32_t i = 0; i < count; i++ )
		of.values [ place + i ] = static_cast < int32_t > ( avc_take ( in.bits, i < AVC_LUMA_VALUES ? of.now.depth : of.now.chroma_depth ) );

	if ( of.look.by_chance )
		avc_chances_open ( in.chances, in.bits );

	square.kind = avc_kind::PLAIN;
	square.values = place;
	square.pattern = AVC_PLAIN_PATTERN;
	square.middle = 7;
	in.stepped = false;
	stock::bytes_fill ( square.counts, 16, sizeof ( square.counts ) );
	stock::bytes_fill ( square.coded, 255, sizeof ( square.coded ) );

}

int32_t films::avc_mode_beside ( const avc_decoder& of, const avc_walk& in, int32_t x, int32_t y ) {

	avc_spot spot = avc_beside ( of, in, x, y, 16, 16 );

	if ( spot.square < 0 )
		return -1;

	const avc_square& square = of.squares [ spot.square ];

	if ( !square.inside ( ) && of.look.inside_only )
		return -1;

	return square.modes [ ( spot.y >> 2 ) * 4 + ( spot.x >> 2 ) ];

}

void films::avc_square_modes ( avc_decoder& of, avc_walk& in ) {

	avc_square& square = *in.square;
	int32_t side = square.wide ? 2 : 1;

	for ( int32_t i = 0; i < 16; i += side * side ) {

		int32_t x = avc_block_x ( i );
		int32_t y = avc_block_y ( i );
		int32_t left = avc_mode_beside ( of, in, x * 4 - 1, y * 4 );
		int32_t above = avc_mode_beside ( of, in, x * 4, y * 4 - 1 );
		int32_t mode = avc_mode_ask ( of, in, left < 0 || above < 0 ? 2 : stock::min ( left, above ) );

		for ( int32_t k = 0; k < side * side; k++ )
			square.modes [ ( y + ( k >> 1 ) ) * 4 + x + ( k & 1 ) ] = static_cast < int8_t > ( mode );

	}

}

int32_t films::avc_refs_most ( const avc_decoder& of, const avc_walk& in, int32_t list ) {

	return in.rules->head.counts [ list ] * ( of.mixed && in.field ? 2 : 1 );

}

void films::avc_square_move ( avc_decoder& of, avc_walk& in, int32_t list, int32_t x, int32_t y, const avc_split& size, avc_shape shape ) {

	avc_square& square = *in.square;
	avc_move move = avc_move_guess ( of, in, list, square.refs [ list ] [ ( y >> 3 ) * 2 + ( x >> 3 ) ], x, y, size.wide, shape );
	avc_move step = avc_step_ask ( of, in, list, x, y );

	move.x = static_cast < int16_t > ( move.x + step.x );
	move.y = static_cast < int16_t > ( move.y + step.y );
	avc_move_fill ( square, list, x, y, size.wide, size.high, move );

	if ( !of.look.by_chance )
		return;

	uint8_t across = static_cast < uint8_t > ( stock::min ( stock::abs ( static_cast < int32_t > ( step.x ) ), AVC_STEP_KEPT_MOST ) );
	uint8_t down = static_cast < uint8_t > ( stock::min ( stock::abs ( static_cast < int32_t > ( step.y ) ), AVC_STEP_KEPT_MOST ) );

	for ( int32_t row = y >> 2; row < ( y + size.high ) >> 2; row++ ) {

		for ( int32_t column = x >> 2; column < ( x + size.wide ) >> 2; column++ ) {

			in.steps->moves [ list ] [ row * 4 + column ] [ 0 ] = across;
			in.steps->moves [ list ] [ row * 4 + column ] [ 1 ] = down;

		}

	}

}

void films::avc_square_whole ( avc_decoder& of, avc_walk& in, int32_t kind ) {

	avc_square& square = *in.square;
	bool both = in.rules->head.kind == avc_slice_kind::B;
	bool one = both ? kind < 4 : kind == 0;
	avc_shape shape = one ? avc_shape::WHOLE : ( both ? ( kind & 1 ) == 0 : kind == 1 ) ? avc_shape::ROWS : avc_shape::COLUMNS;
	avc_split size { 0, shape == avc_shape::COLUMNS ? 8 : 16, shape == avc_shape::ROWS ? 8 : 16 };
	int32_t ways [ 2 ] = { both ? kind : 1, 1 };

	if ( both && !one )
		for ( int32_t i = 0; i < 2; i++ )
			ways [ i ] = avc_ways [ ( kind - 4 ) >> 1 ] [ i ];

	for ( int32_t list = 0; list < 2; list++ ) {

		for ( int32_t part = 0; part < ( one ? 1 : 2 ); part++ ) {

			if ( ( ( ways [ part ] >> list ) & 1 ) == 0 )
				continue;

			int32_t from = shape == avc_shape::ROWS ? part * 2 : part;
			int8_t ref = static_cast < int8_t > ( avc_ref_ask ( of, in, list, from, avc_refs_most ( of, in, list ) ) );

			for ( int32_t i = 0; i < 4; i++ )
				if ( one || ( shape == avc_shape::ROWS ? i >> 1 : i & 1 ) == part )
					square.refs [ list ] [ i ] = ref;

		}

	}

	for ( int32_t list = 0; list < 2; list++ )
		for ( int32_t part = 0; part < ( one ? 1 : 2 ); part++ )
			if ( ( ways [ part ] >> list ) & 1 )
				avc_square_move ( of, in, list, shape == avc_shape::COLUMNS ? part * 8 : 0, shape == avc_shape::ROWS ? part * 8 : 0, size, shape );

}

bool films::avc_square_parts ( avc_decoder& of, avc_walk& in, bool plain ) {

	avc_square& square = *in.square;
	bool both = in.rules->head.kind == avc_slice_kind::B;
	avc_split parts [ 4 ];
	int32_t guessed = 0;
	bool wide = true;

	for ( int32_t part = 0; part < 4; part++ ) {

		parts [ part ] = avc_splits [ both ? 1 : 0 ] [ avc_part_ask ( of, in ) ];

		if ( parts [ part ].ways == 0 )
			guessed |= 1 << part;

		wide = wide && ( parts [ part ].ways == 0 ? of.now.coarse : parts [ part ].wide + parts [ part ].high == 16 );

	}

	if ( in.damaged )
		return false;

	if ( guessed != 0 )
		avc_guess_whole ( of, in, guessed );

	for ( int32_t list = 0; list < 2; list++ )
		for ( int32_t part = 0; part < 4; part++ )
			if ( ( parts [ part ].ways >> list ) & 1 )
				square.refs [ list ] [ part ] = plain ? 0 : static_cast < int8_t > ( avc_ref_ask ( of, in, list, part, avc_refs_most ( of, in, list ) ) );

	for ( int32_t list = 0; list < 2; list++ )
		for ( int32_t part = 0; part < 4; part++ )
			if ( ( parts [ part ].ways >> list ) & 1 )
				for ( int32_t y = 0; y < 8; y += parts [ part ].high )
					for ( int32_t x = 0; x < 8; x += parts [ part ].wide )
						avc_square_move ( of, in, list, ( part & 1 ) * 8 + x, ( part >> 1 ) * 8 + y, parts [ part ], avc_shape::WHOLE );

	return wide;

}

int32_t films::avc_chroma_quant ( const avc_decoder& of, int32_t quant, int32_t which ) {

	const uint8_t made [ 22 ] = { 29, 30, 31, 32, 32, 33, 34, 34, 35, 35, 36, 36, 37, 37, 37, 38, 38, 38, 39, 39, 39, 39 };
	int32_t whole = stock::clamp ( quant + of.look.offsets [ which ], -6 * ( of.now.chroma_depth - 8 ), 51 );

	return whole < 30 ? whole : made [ whole - 30 ];

}

void films::avc_square_settle ( const avc_decoder& of, avc_walk& in ) {

	avc_square& square = *in.square;
	int32_t quant = square.kind == avc_kind::PLAIN ? 0 : in.quant;

	square.quant = static_cast < int8_t > ( quant );
	square.untouched = of.now.exact && square.kind != avc_kind::PLAIN && quant + 6 * ( of.now.depth - 8 ) == 0;

	for ( int32_t i = 0; i < 2; i++ )
		square.chroma_quants [ i ] = static_cast < int8_t > ( avc_chroma_quant ( of, quant, i ) );

	for ( int32_t i = 0; i < 16; i++ )
		if ( square.counts [ 0 ] [ i ] != 0 )
			square.solid |= static_cast < uint16_t > ( square.wide ? 0x33 << ( ( i & 2 ) + ( i & 8 ) ) : 1 << i );

	avc_who_fill ( of, in );

}