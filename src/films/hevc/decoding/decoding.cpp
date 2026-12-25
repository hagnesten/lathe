#include "films/hevc/decoding/decoding.h"
#include "films/hevc/beside/beside.h"
#include "films/hevc/drawing/drawing.h"
#include "films/hevc/heading/heading.h"
#include "films/hevc/keeping/keeping.h"
#include "films/hevc/offsets/offsets.h"
#include "films/hevc/scales/scales.h"
#include "films/hevc/sets/sets.h"
#include "films/hevc/smoothing/smoothing.h"
#include "films/hevc/walking/walking.h"
#include "jobs/loops/loops.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"

films::hevc_decoder::~hevc_decoder ( ) {

	for ( hevc_slice* one : slices )
		stock::destroy ( one );

}

films::hevc_decoder* films::hevc_open ( ) {

	return stock::create < hevc_decoder > ( stock::memory_tag::DATA );

}

void films::hevc_close ( hevc_decoder* of ) {

	if ( of )
		stock::destroy ( of );

}

bool films::hevc_sets_read ( hevc_decoder& of, int32_t type, avc_bits& from, stock::text& why ) {

	of.laid = -1;

	return type == HEVC_UNIT_RULES ? hevc_rules_read ( of, from, why ) : hevc_looks_read ( of, from, why );

}

bool films::hevc_setup ( hevc_decoder& of, const uint8_t* bytes, int64_t size, stock::text& why ) {

	int64_t at = HEVC_SETUP_LEAST;

	why = stock::text ( "an H.265 film's setup is damaged" );

	if ( size < HEVC_SETUP_LEAST )
		return false;

	of.length_size = ( bytes [ 21 ] & 3 ) + 1;

	for ( int32_t group = 0; group < bytes [ 22 ]; group++ ) {

		if ( at + 3 > size )
			return false;

		int32_t type = bytes [ at ] & 63;
		int32_t count = bytes [ at + 1 ] << 8 | bytes [ at + 2 ];

		at += 3;

		for ( int32_t i = 0; i < count; i++ ) {

			if ( at + 2 > size )
				return false;

			int64_t length = bytes [ at ] << 8 | bytes [ at + 1 ];
			avc_bits bits;

			at += 2;

			if ( length < 2 || at + length > size )
				return false;

			bool base = ( bytes [ at ] & 1 ) == 0 && bytes [ at + 1 ] >> 3 == 0;

			if ( base && ( type == HEVC_UNIT_RULES || type == HEVC_UNIT_LOOKS ) && avc_unit_open ( bits, bytes + at + 2, length - 2, of.unit ) && !hevc_sets_read ( of, type, bits, why ) )
				return false;

			at += length;

		}

	}

	why = stock::text ( );

	return true;

}

bool films::hevc_unit_next ( const hevc_decoder& of, const uint8_t* bytes, int64_t size, int64_t& at, int64_t& from, int64_t& length ) {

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

const films::raw_picture* films::hevc_decode ( hevc_decoder& of, const uint8_t* bytes, int64_t size, jobs::pool& on, stock::text& why ) {

	int64_t at = 0;
	int64_t from = 0;
	int64_t length = 0;
	stock::text problem;

	of.begun = false;

	while ( hevc_unit_next ( of, bytes, size, at, from, length ) )
		if ( length > 2 && !hevc_unit_read ( of, bytes + from, length, on, why ) && problem.size ( ) == 0 )
			problem = why;

	hevc_picture_finish ( of, on );

	if ( !of.begun ) {

		why = problem;
		return nullptr;

	}

	why = stock::text ( );

	if ( !of.shown_now )
		return nullptr;

	hevc_picture_show ( of );

	return &of.shown;

}

bool films::hevc_unit_read ( hevc_decoder& of, const uint8_t* bytes, int64_t size, jobs::pool& on, stock::text& why ) {

	int32_t type = ( bytes [ 0 ] >> 1 ) & 63;
	int32_t above = ( bytes [ 0 ] & 1 ) << 5 | bytes [ 1 ] >> 3;
	int32_t layer = ( bytes [ 1 ] & 7 ) - 1;
	bool sets = type == HEVC_UNIT_RULES || type == HEVC_UNIT_LOOKS;
	avc_bits bits;

	if ( above > 0 || layer < 0 )
		return true;

	if ( type >= HEVC_UNIT_END_FIRST && type <= HEVC_UNIT_END_LAST ) {

		hevc_picture_finish ( of, on );
		of.past.fresh = true;
		return true;

	}

	if ( !sets && ( type > HEVC_UNIT_SLICE_LAST || ( type >= HEVC_UNIT_SPARE_FIRST && type <= HEVC_UNIT_SPARE_LAST ) ) )
		return true;

	if ( !avc_unit_open ( bits, bytes + 2, size - 2, of.unit ) )
		return true;

	if ( sets ) {

		hevc_picture_finish ( of, on );
		return hevc_sets_read ( of, type, bits, why );

	}

	return hevc_slice_read ( of, bits, type, layer, on, why );

}

bool films::hevc_slice_read ( hevc_decoder& of, avc_bits& bits, int32_t type, int32_t layer, jobs::pool& on, stock::text& why ) {

	hevc_head head;

	if ( avc_look ( bits, 1 ) != 0 )
		hevc_picture_finish ( of, on );

	if ( ( !hevc_kind_starts ( type ) && of.past.fresh ) || ( hevc_kind_lost ( type ) && of.past.leaving ) )
		return true;

	if ( !hevc_head_read ( of, type, layer, bits, head, why ) )
		return false;

	if ( head.first && !hevc_picture_begin ( of, head, why ) )
		return false;

	if ( of.slice_count >= of.now.across * of.now.down )
		return true;

	if ( of.slice_count == of.slices.count ( ) )
		of.slices.push ( stock::create < hevc_slice > ( stock::memory_tag::DATA ) );

	hevc_slice& slice = *of.slices [ of.slice_count ];

	if ( head.kind != hevc_slice_kind::I && of.near_before + of.near_after + of.near_far == 0 ) {

		why = stock::text ( "a picture of an H.265 film is damaged" );
		return false;

	}

	slice.head = head;
	hevc_lists_make ( of, slice );
	of.pictures [ of.current ].names.push ( slice.names );
	hevc_slice_walk ( of, of.slice_count++, bits );

	return true;

}

bool films::hevc_picture_lay ( hevc_decoder& of, int32_t looks ) {

	if ( of.laid == looks )
		return true;

	of.laid = -1;
	of.shift_across = of.now.chroma == 1 || of.now.chroma == 2 ? 1 : 0;
	of.shift_down = of.now.chroma == 1 ? 1 : 0;
	of.across = ( of.now.across << of.now.unit ) >> 2;
	of.down = ( of.now.down << of.now.unit ) >> 2;
	of.strides [ 0 ] = of.across * 4;
	of.strides [ 1 ] = of.now.chroma == 0 ? 0 : of.strides [ 0 ] >> of.shift_across;
	of.strides [ 2 ] = of.strides [ 1 ];

	if ( !hevc_tiles_make ( of ) )
		return false;

	hevc_turns_make ( of );
	hevc_weights_make ( of );
	of.laid = looks;

	return true;

}

bool films::hevc_picture_begin ( hevc_decoder& of, const hevc_head& head, stock::text& why ) {

	const hevc_looks& look = of.looks [ head.looks ];
	const hevc_rules& rules = of.rules [ look.rules ];
	bool starts = hevc_kind_starts ( head.type );
	bool changed = rules.width != of.now.width || rules.height != of.now.height || rules.unit != of.now.unit || rules.chroma != of.now.chroma || rules.depth != of.now.depth;

	if ( changed && !starts ) {

		why = stock::text ( "an H.265 film changes its size without a fresh start" );
		return false;

	}

	if ( of.laid != head.looks ) {

		of.look = look;
		of.now = rules;

	}

	if ( changed ) {

		hevc_kept_forget ( of );
		of.current = -1;

		for ( hevc_picture& one : of.pictures )
			one.serial = 0;

	}

	if ( !hevc_picture_lay ( of, head.looks ) ) {

		why = stock::text ( "a picture of an H.265 film is damaged" );
		return false;

	}

	if ( starts ) {

		of.past.leaving = of.past.fresh || head.type <= HEVC_KIND_FRESH_LAST;
		of.past.fresh = false;

		if ( of.past.leaving )
			hevc_kept_forget ( of );

	}

	int32_t order = hevc_order_make ( of, head );

	hevc_kept_settle ( of, head, order );
	of.current = hevc_slot_take ( of );

	hevc_picture& made = of.pictures [ of.current ];

	hevc_planes_make ( of, made );
	made.order = order;
	made.serial = ++of.serial;
	made.near = true;
	made.far = false;
	of.shown_now = head.shown;
	of.spots.fill ( of.across * of.down, hevc_spot { } );
	of.trees.fill ( of.now.across * of.now.down, hevc_tree { } );
	of.tasks.clear ( );
	of.values.clear ( );
	of.slice_count = 0;
	of.last_quant = head.quant;
	of.open = true;

	return true;

}

void films::hevc_picture_smooth ( hevc_decoder& of, jobs::pool& on ) {

	bool smooth = false;
	bool offsets = false;

	for ( int32_t i = 0; i < of.slice_count; i++ ) {

		const hevc_head& head = of.slices [ i ]->head;

		smooth = smooth || !head.smooth_off;
		offsets = offsets || head.offsets_luma || head.offsets_chroma;

	}

	for ( int32_t pass = 0; pass < 2 && smooth; pass++ )
		jobs::parallel_for ( on, of.now.down, 1, [ & ] ( const jobs::piece& part ) {

			for ( int64_t row = part.begin; row < part.end; row++ )
				hevc_smooth_row ( of, static_cast < int32_t > ( row ), pass == 1 );

		} );

	if ( !offsets )
		return;

	hevc_picture& now = of.pictures [ of.current ];

	for ( int32_t plane = 0; plane < 3; plane++ )
		of.before [ plane ].resize ( now.planes [ plane ].count ( ) );

	jobs::parallel_for ( on, of.now.down, 1, [ & ] ( const jobs::piece& part ) {

		for ( int32_t plane = 0; plane < ( of.now.chroma == 0 ? 1 : 3 ); plane++ ) {

			int64_t row = static_cast < int64_t > ( of.strides [ plane ] ) * ( ( 1 << of.now.unit ) >> ( plane == 0 ? 0 : of.shift_down ) );

			stock::bytes_copy ( of.before [ plane ].data ( ) + part.begin * row, now.planes [ plane ].data ( ) + part.begin * row, ( part.end - part.begin ) * row * 2 );

		}

	} );

	jobs::parallel_for ( on, of.now.down, 1, [ & ] ( const jobs::piece& part ) {

		for ( int64_t y = part.begin; y < part.end; y++ )
			for ( int32_t x = 0; x < of.now.across; x++ )
				hevc_offsets_draw ( of, x, static_cast < int32_t > ( y ) );

	} );

}

void films::hevc_picture_finish ( hevc_decoder& of, jobs::pool& on ) {

	if ( !of.open )
		return;

	of.open = false;

	jobs::parallel_waves ( on, of.now.across, of.now.down, HEVC_LAG, HEVC_GRAIN, [ & ] ( int32_t x, int32_t y ) {

		hevc_tree_draw ( of, x, y );

	} );

	hevc_picture_smooth ( of, on );
	of.begun = true;

}

void films::hevc_picture_show ( hevc_decoder& of ) {

	const hevc_rules& rules = of.now;
	const hevc_picture& from = of.pictures [ of.current ];
	raw_picture& to = of.shown;

	to.width = rules.width - rules.left - rules.right;
	to.height = rules.height - rules.top - rules.bottom;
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