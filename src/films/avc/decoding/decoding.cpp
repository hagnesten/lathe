#include "films/avc/decoding/decoding.h"
#include "films/avc/bits/bits.h"
#include "films/avc/drawing/drawing.h"
#include "films/avc/heading/heading.h"
#include "films/avc/keeping/keeping.h"
#include "films/avc/lists/lists.h"
#include "films/avc/sets/sets.h"
#include "films/avc/smoothing/smoothing.h"
#include "films/avc/squares/squares.h"
#include "films/avc/turning/turning.h"
#include "films/avc/words/words.h"
#include "jobs/loops/loops.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"

films::avc_decoder::~avc_decoder ( ) {

	for ( avc_slice* one : slices )
		stock::destroy ( one );

}

films::avc_decoder* films::avc_open ( ) {

	avc_decoder* made = stock::create < avc_decoder > ( stock::memory_tag::DATA );

	if ( made )
		avc_words_make ( made->words );

	return made;

}

void films::avc_close ( avc_decoder* of ) {

	if ( of )
		stock::destroy ( of );

}

bool films::avc_setup ( avc_decoder& of, const uint8_t* bytes, int64_t size, stock::text& why ) {

	int64_t at = 6;

	why = stock::text ( "an H.264 film's setup is damaged" );

	if ( size < AVC_SETUP_LEAST || bytes [ 0 ] != 1 )
		return false;

	of.length_size = ( bytes [ 4 ] & 3 ) + 1;

	int32_t count = bytes [ 5 ] & 31;

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		for ( int32_t i = 0; i < count; i++ ) {

			if ( at + 2 > size )
				return false;

			int64_t length = bytes [ at ] << 8 | bytes [ at + 1 ];
			avc_bits bits;

			at += 2;

			if ( length < 1 || at + length > size )
				return false;

			int32_t kind = bytes [ at ] & 31;

			if ( avc_unit_open ( bits, bytes + at + 1, length - 1, of.unit ) ) {

				if ( kind == 7 && !avc_rules_read ( of, bits, why ) )
					return false;

				if ( kind == 8 && !avc_looks_read ( of, bits, why ) )
					return false;

			}

			at += length;

		}

		if ( pass == 0 ) {

			if ( at >= size )
				return false;

			count = bytes [ at++ ];

		}

	}

	why = stock::text ( );

	return true;

}

bool films::avc_unit_next ( const avc_decoder& of, const uint8_t* bytes, int64_t size, int64_t& at, int64_t& from, int64_t& length ) {

	if ( of.length_size > 0 ) {

		if ( at + of.length_size > size )
			return false;

		length = 0;

		for ( int32_t i = 0; i < of.length_size; i++ )
			length = length << 8 | bytes [ at++ ];

		from = at;
		length = stock::min ( length, size - at );
		at += length;

		return true;

	}

	while ( at + 3 <= size && !( bytes [ at ] == 0 && bytes [ at + 1 ] == 0 && bytes [ at + 2 ] == 1 ) )
		at++;

	if ( at + 3 > size )
		return false;

	at += 3;
	from = at;

	while ( at + 3 <= size && !( bytes [ at ] == 0 && bytes [ at + 1 ] == 0 && bytes [ at + 2 ] <= 1 ) )
		at++;

	if ( at + 3 > size )
		at = size;

	length = at - from;

	return true;

}

const films::raw_picture* films::avc_decode ( avc_decoder& of, const uint8_t* bytes, int64_t size, jobs::pool& on, stock::text& why ) {

	int64_t at = 0;
	int64_t from = 0;
	int64_t length = 0;
	stock::text problem;

	of.begun = false;

	while ( avc_unit_next ( of, bytes, size, at, from, length ) )
		if ( length > 0 && !avc_unit_read ( of, bytes + from, length, on, why ) && problem.size ( ) == 0 )
			problem = why;

	avc_picture_finish ( of, on );

	if ( !of.begun ) {

		why = problem;
		return nullptr;

	}

	why = stock::text ( );

	if ( of.pictures [ of.current ].parts != AVC_BOTH )
		return nullptr;

	avc_picture_show ( of );

	return &of.shown;

}

bool films::avc_unit_read ( avc_decoder& of, const uint8_t* bytes, int64_t size, jobs::pool& on, stock::text& why ) {

	int32_t unit = bytes [ 0 ] & 31;
	int32_t keep = ( bytes [ 0 ] >> 5 ) & 3;
	avc_bits bits;

	if ( unit >= 2 && unit <= 4 ) {

		why = stock::text ( "it is H.264 with each picture's data in parts, which Lathe does not read" );
		return false;

	}

	if ( unit != 1 && unit != 5 && unit != 7 && unit != 8 )
		return true;

	if ( !avc_unit_open ( bits, bytes + 1, size - 1, of.unit ) )
		return true;

	if ( unit == 7 || unit == 8 ) {

		avc_picture_finish ( of, on );

		return unit == 7 ? avc_rules_read ( of, bits, why ) : avc_looks_read ( of, bits, why );

	}

	return avc_slice_read ( of, bits, unit, keep, on, why );

}

bool films::avc_slice_read ( avc_decoder& of, avc_bits& bits, int32_t unit, int32_t keep, jobs::pool& on, stock::text& why ) {

	avc_head head;

	if ( !avc_head_read ( of, unit, keep, bits, head, why ) )
		return why.size ( ) == 0;

	if ( of.open && avc_head_apart ( of.slices [ 0 ]->head, head ) )
		avc_picture_finish ( of, on );

	if ( !of.open && !avc_picture_begin ( of, head, why ) )
		return false;

	if ( of.slice_count >= of.now.across * of.rows )
		return true;

	if ( of.slice_count == of.slices.count ( ) )
		of.slices.push ( stock::create < avc_slice > ( stock::memory_tag::DATA ) );

	avc_slice& slice = *of.slices [ of.slice_count ];

	slice.head = head;
	avc_lists_make ( of, slice );
	avc_groups_make ( of, head );
	avc_slice_walk ( of, of.slice_count++, bits );

	return true;

}

bool films::avc_picture_pairs ( const avc_decoder& of, const avc_head& head ) {

	if ( of.current < 0 || head.parts == AVC_BOTH || head.fresh )
		return false;

	const avc_picture& now = of.pictures [ of.current ];

	return now.coding == avc_coding::FIELDS && now.parts == AVC_BOTH - head.parts && now.number == head.number && of.looks [ head.looks ].rules == of.look.rules;

}

void films::avc_sizes_set ( avc_decoder& of ) {

	of.chroma_wide = of.now.chroma == 0 ? 0 : of.now.chroma == 3 ? 16 : 8;
	of.chroma_high = of.now.chroma == 0 ? 0 : of.now.chroma == 1 ? 8 : 16;
	of.strides [ 0 ] = of.now.across * 16;
	of.strides [ 1 ] = of.now.across * of.chroma_wide;
	of.strides [ 2 ] = of.strides [ 1 ];

}

bool films::avc_picture_begin ( avc_decoder& of, const avc_head& head, stock::text& why ) {

	const avc_looks& look = of.looks [ head.looks ];
	const avc_rules& rules = of.rules [ look.rules ];
	bool second = avc_picture_pairs ( of, head );
	bool changed = rules.across != of.now.across || rules.down != of.now.down || rules.chroma != of.now.chroma || rules.depth != of.now.depth;

	if ( changed && !head.fresh && of.now.set ) {

		why = stock::text ( "an H.264 film changes its size without a fresh start" );
		return false;

	}

	of.look = look;
	of.now = rules;
	avc_sizes_set ( of );

	if ( changed ) {

		avc_forget ( of );
		of.current = -1;

	}

	if ( !second ) {

		if ( of.now.gaps || of.serial > 0 )
			avc_gaps_fill ( of, head );

		of.current = avc_slot_take ( of );

		avc_picture& made = of.pictures [ of.current ];

		avc_planes_make ( of, made );
		made.near = 0;
		made.far = 0;
		made.parts = 0;
		made.number = head.number;
		made.serial = ++of.serial;
		made.missing = false;
		made.coding = head.parts != AVC_BOTH ? avc_coding::FIELDS : of.now.mixed ? avc_coding::MIXED : avc_coding::FRAME;

		for ( avc_square& one : made.squares )
			one.slice = -1;

	}

	avc_picture& now = of.pictures [ of.current ];
	int32_t orders [ 2 ] = { now.orders [ 0 ], now.orders [ 1 ] };

	avc_order_make ( of, head, orders );
	now.orders [ 0 ] = second || ( head.parts & AVC_TOP ) != 0 ? orders [ 0 ] : orders [ 1 ];
	now.orders [ 1 ] = second || ( head.parts & AVC_BOTTOM ) != 0 ? orders [ 1 ] : orders [ 0 ];
	of.parts = head.parts;
	of.mixed = now.coding == avc_coding::MIXED;
	of.rows = head.parts == AVC_BOTH ? of.now.down : of.now.down / 2;
	of.first = head.parts == AVC_BOTTOM ? of.now.across * of.rows : 0;
	of.squares = now.squares.data ( );
	of.steps.resize ( of.now.across * of.now.down );
	of.values.clear ( );
	of.slice_count = 0;
	of.done = 0;
	of.open = true;
	avc_turns_make ( of );

	return true;

}

void films::avc_picture_finish ( avc_decoder& of, jobs::pool& on ) {

	if ( !of.open )
		return;

	of.open = false;

	int32_t lows = of.mixed ? 2 : 1;
	bool smooth = false;

	for ( int32_t i = 0; i < of.slice_count; i++ )
		smooth = smooth || of.slices [ i ]->head.smooth != 1;

	jobs::parallel_waves ( on, of.now.across, of.rows / lows, AVC_LAG, AVC_GRAIN, [ & ] ( int32_t x, int32_t y ) {

		for ( int32_t low = 0; low < lows; low++ )
			avc_square_draw ( of, x, y * lows + low );

	} );

	if ( smooth )
		jobs::parallel_waves ( on, of.now.across, of.rows / lows, AVC_LAG, AVC_GRAIN, [ & ] ( int32_t x, int32_t y ) {

			for ( int32_t low = 0; low < lows; low++ )
				avc_square_smooth ( of, x, y * lows + low );

		} );

	of.pictures [ of.current ].parts |= of.parts;
	avc_keep ( of, of.slices [ 0 ]->head );
	of.begun = true;

}

void films::avc_picture_show ( avc_decoder& of ) {

	const avc_rules& rules = of.now;
	const avc_picture& from = of.pictures [ of.current ];
	raw_picture& to = of.shown;

	to.width = rules.across * 16 - rules.left - rules.right;
	to.height = rules.down * 16 - rules.top - rules.bottom;
	to.across = rules.chroma == 3 ? 0 : 1;
	to.down = rules.chroma < 2 ? 1 : 0;
	to.depth = rules.depth;
	to.space = rules.space;
	to.full = rules.full;

	for ( int32_t plane = 0; plane < 3; plane++ ) {

		int32_t across = plane == 0 ? 0 : to.across;
		int32_t down = plane == 0 ? 0 : to.down;
		int32_t wide = ( to.width + across ) >> across;
		int32_t high = ( to.height + down ) >> down;

		to.strides [ plane ] = wide;

		if ( plane > 0 && rules.chroma == 0 ) {

			to.planes [ plane ].fill ( wide * high, static_cast < uint16_t > ( 1 << ( rules.depth - 1 ) ) );
			continue;

		}

		to.planes [ plane ].resize ( wide * high );

		const uint16_t* source = from.planes [ plane ].data ( ) + static_cast < int64_t > ( rules.top >> down ) * of.strides [ plane ] + ( rules.left >> across );

		for ( int32_t y = 0; y < high; y++ )
			stock::bytes_copy ( to.planes [ plane ].data ( ) + static_cast < int64_t > ( y ) * wide, source + static_cast < int64_t > ( y ) * of.strides [ plane ], wide * 2 );

	}

}