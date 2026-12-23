#include "films/av1/decoding/decoding.h"
#include "films/av1/blocks/blocks.h"
#include "films/av1/dering/dering.h"
#include "films/av1/fields/fields.h"
#include "films/av1/grain/grain.h"
#include "films/av1/growing/growing.h"
#include "films/av1/heading/heading.h"
#include "films/av1/moving/moving.h"
#include "films/av1/restoring/restoring.h"
#include "films/av1/sequencing/sequencing.h"
#include "films/av1/smoothing/smoothing.h"
#include "jobs/loops/loops.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"

films::av1_decoder* films::av1_open ( ) {

	return stock::create < av1_decoder > ( stock::memory_tag::DATA );

}

void films::av1_close ( av1_decoder* of ) {

	if ( !of )
		return;

	for ( av1_tile* one : of->tiles )
		stock::destroy ( one );

	stock::destroy ( of );

}

bool films::av1_unit_next ( const uint8_t* bytes, int64_t size, int64_t& at, av1_unit& out ) {

	if ( at >= size )
		return false;

	uint8_t head = bytes [ at++ ];
	int64_t length = 0;

	out = av1_unit { };
	out.kind = ( head >> 3 ) & 15;
	out.layered = ( head & 4 ) != 0;

	if ( head & 128 )
		return false;

	if ( out.layered ) {

		if ( at >= size )
			return false;

		out.temporal = bytes [ at ] >> 5;
		out.spatial = ( bytes [ at++ ] >> 3 ) & 3;

	}

	if ( head & 2 ) {

		bool more = true;

		for ( int32_t i = 0; more; i++ ) {

			if ( i == 5 || at >= size )
				return false;

			length |= static_cast < int64_t > ( bytes [ at ] & 127 ) << ( i * 7 );
			more = ( bytes [ at++ ] & 128 ) != 0;

		}

	} else
		length = size - at;

	out.bytes = bytes + at;
	out.size = stock::min ( length, size - at );
	at += out.size;

	return out.size == length;

}

bool films::av1_begins ( const uint8_t* bytes, int64_t size ) {

	int64_t at = 0;
	bool told = false;
	bool still = false;
	bool more = true;

	while ( more ) {

		av1_unit unit;

		more = av1_unit_next ( bytes, size, at, unit );

		if ( unit.size == 0 )
			continue;

		if ( unit.kind == AV1_UNIT_SEQUENCE ) {

			told = true;
			still = ( unit.bytes [ 0 ] & AV1_BEGIN_STILL ) != 0;

		} else if ( unit.kind == AV1_UNIT_HEAD || unit.kind == AV1_UNIT_FRAME )
			return told && ( still || ( unit.bytes [ 0 ] & AV1_BEGIN_MASK ) == AV1_BEGIN_KEY );

	}

	return false;

}

void films::av1_setup ( av1_decoder& of, const uint8_t* bytes, int64_t size ) {

	if ( size <= AV1_SETUP_HEAD || bytes [ 0 ] != AV1_SETUP_MARK )
		return;

	av1_unit unit;
	int64_t at = AV1_SETUP_HEAD;

	while ( av1_unit_next ( bytes, size, at, unit ) )
		if ( unit.kind == AV1_UNIT_SEQUENCE ) {

			flat_bits from;
			stock::text ignored;

			from.bytes = unit.bytes;
			from.size = unit.size;
			of.told = av1_sequence_read ( from, of.sequence, ignored );
			of.layers = of.sequence.layers [ 0 ].covers;

		}

}

const films::raw_picture* films::av1_decode ( av1_decoder& of, const uint8_t* bytes, int64_t size, jobs::pool& on, stock::text& why ) {

	const raw_picture* shown = nullptr;
	av1_unit unit;
	int64_t at = 0;

	of.head_seen = false;

	while ( at < size ) {

		bool good = av1_unit_next ( bytes, size, at, unit );

		if ( !good )
			why = stock::text ( "a piece of AV1 is longer than its packet" );

		if ( !good || !av1_unit_read ( of, unit, on, shown, why ) ) {

			of.broken = true;
			of.head_seen = false;
			return nullptr;

		}

	}

	if ( of.head_seen ) {

		why = stock::text ( "an AV1 frame ends before its last tile" );
		of.broken = true;
		of.head_seen = false;
		return nullptr;

	}

	return shown;

}

bool films::av1_unit_read ( av1_decoder& of, const av1_unit& unit, jobs::pool& on, const raw_picture*& shown, stock::text& why ) {

	flat_bits from;

	from.bytes = unit.bytes;
	from.size = unit.size;

	if ( unit.kind == AV1_UNIT_SEQUENCE ) {

		av1_sequence told;

		if ( of.head_seen || !av1_sequence_read ( from, told, why ) ) {

			if ( of.head_seen )
				why = stock::text ( "an AV1 film changes its shape inside a frame" );

			return false;

		}

		of.sequence = told;
		of.layers = told.layers [ 0 ].covers;
		of.told = true;

		return true;

	}

	if ( unit.kind != AV1_UNIT_HEAD && unit.kind != AV1_UNIT_HEAD_AGAIN && unit.kind != AV1_UNIT_TILES && unit.kind != AV1_UNIT_FRAME )
		return true;

	if ( of.layers && unit.layered && !( ( of.layers >> unit.temporal ) & ( of.layers >> ( unit.spatial + 8 ) ) & 1u ) )
		return true;

	if ( !of.told ) {

		why = stock::text ( "an AV1 frame comes before the film's own description" );
		return false;

	}

	if ( unit.kind == AV1_UNIT_TILES ) {

		if ( !of.head_seen ) {

			why = stock::text ( "tiles of an AV1 frame come without a head" );
			return false;

		}

		return av1_tiles_read ( of, unit.bytes, unit.size, on, shown, why );

	}

	if ( of.head_seen )
		return unit.kind != AV1_UNIT_FRAME;

	of.temporal = unit.temporal;
	of.spatial = unit.spatial;

	if ( !av1_head_read ( of, from, why ) )
		return false;

	if ( of.head.repeat )
		return av1_frame_repeat ( of, on, shown, why );

	av1_frame_start ( of );
	of.head_seen = true;
	of.tiles_read = 0;

	if ( unit.kind != AV1_UNIT_FRAME )
		return true;

	flat_even ( from );

	int64_t used = from.at >> 3;

	return av1_tiles_read ( of, unit.bytes + used, stock::max < int64_t > ( unit.size - used, 0 ), on, shown, why );

}

bool films::av1_frame_repeat ( av1_decoder& of, jobs::pool& on, const raw_picture*& shown, stock::text& why ) {

	int32_t which = of.slots [ of.head.repeated ];
	const av1_frame& from = of.frames [ which ];

	if ( of.broken && from.kind != av1_kind::KEY ) {

		why = stock::text ( "an AV1 frame builds on a damaged frame" );
		return false;

	}

	if ( from.kind == av1_kind::KEY ) {

		for ( int32_t& one : of.slots )
			one = which;

		of.broken = false;

	}

	shown = av1_frame_show ( of, from.picture, from.grain, on );

	return true;

}

void films::av1_picture_make ( const av1_decoder& of, raw_picture& to, int32_t width ) {

	const uint8_t spaces [ 11 ] = { 7, 2, 0, 0, 0, 1, 1, 4, 0, 5, 5 };
	const av1_sequence& all = of.sequence;
	int32_t height = of.head.height;
	bool same = to.width == width && to.height == height && to.across == all.across && to.down == all.down;

	to.width = width;
	to.height = height;
	to.across = all.across;
	to.down = all.down;
	to.depth = all.depth;
	to.space = all.space < 11 ? spaces [ all.space ] : 0;
	to.full = all.full;

	for ( int32_t plane = 0; !same && plane < 3; plane++ ) {

		int32_t wide = ( ( width + AV1_ROOM - 1 ) & ~( AV1_ROOM - 1 ) ) >> ( plane ? to.across : 0 );
		int32_t high = ( ( height + AV1_ROOM - 1 ) & ~( AV1_ROOM - 1 ) ) >> ( plane ? to.down : 0 );

		to.strides [ plane ] = wide;
		to.planes [ plane ].fill ( static_cast < int64_t > ( wide ) * high, static_cast < uint16_t > ( 0 ) );

	}

}

void films::av1_frame_start ( av1_decoder& of ) {

	const av1_head& head = of.head;

	for ( int32_t i = 0; i < AV1_FRAMES; i++ ) {

		bool used = false;

		for ( int32_t slot : of.slots )
			used = used || slot == i;

		if ( !used )
			of.now = i;

	}

	av1_frame& now = of.frames [ of.now ];
	int64_t cells = static_cast < int64_t > ( head.cols ) * head.rows;

	av1_picture_make ( of, now.picture, head.width );
	now.kind = head.kind;
	now.order = head.order;
	now.cols = head.cols;
	now.rows = head.rows;
	now.kept = of.kept;
	now.grain = head.grain;
	now.chances = of.chances;

	for ( int32_t i = 0; i < AV1_REFS_ALL; i++ )
		now.orders [ i ] = head.orders [ i ];

	now.segments.fill ( cells, static_cast < uint8_t > ( 0 ) );

	if ( head.segments && !head.segment_map && of.segments_before )
		stock::bytes_copy ( now.segments.data ( ), of.segments_before, cells );

	if ( of.blocks.count ( ) != cells )
		of.blocks.fill ( cells, av1_block { } );

	of.grid.fill ( cells, -1 );
	of.sizes [ 0 ].fill ( cells, static_cast < uint8_t > ( 0 ) );
	of.sizes [ 1 ].fill ( cells, static_cast < uint8_t > ( 0 ) );
	of.derings.fill ( static_cast < int64_t > ( ( head.cols + 15 ) >> 4 ) * ( ( head.rows + 15 ) >> 4 ), static_cast < int8_t > ( -1 ) );

	for ( int32_t i = 0; i < 3; i++ ) {

		if ( head.mend [ i ] == av1_mend_kind::NONE )
			continue;

		int32_t across = i ? of.sequence.across : 0;
		int32_t down = i ? of.sequence.down : 0;
		int32_t half = 1 << ( head.mend_shift [ i ] - 1 );

		of.mend_cols [ i ] = stock::max ( ( ( ( head.wide + across ) >> across ) + half ) >> head.mend_shift [ i ], 1 );
		of.mend_rows [ i ] = stock::max ( ( ( ( head.height + down ) >> down ) + half ) >> head.mend_shift [ i ], 1 );
		of.mends [ i ].fill ( static_cast < int64_t > ( of.mend_cols [ i ] ) * of.mend_rows [ i ], av1_mend { } );

	}

	of.scales [ 0 ] = av1_scale { };
	of.scales [ 0 ].from = &now.picture;

	for ( int32_t i = 1; !head.intra && i < AV1_REFS_ALL; i++ )
		av1_scale_set ( head, of.frames [ of.slots [ head.refs [ i - 1 ] ] ].picture, of.scales [ i ] );

	if ( head.field )
		av1_field_make ( of );

}

bool films::av1_tiles_read ( av1_decoder& of, const uint8_t* bytes, int64_t size, jobs::pool& on, const raw_picture*& shown, stock::text& why ) {

	const av1_head& head = of.head;
	int32_t count = head.tile_cols * head.tile_rows;
	int32_t first = 0;
	int32_t last = count - 1;
	flat_bits from;

	from.bytes = bytes;
	from.size = size;

	if ( count > 1 && flat_flag ( from ) ) {

		first = flat_number ( from, head.tile_col_log + head.tile_row_log );
		last = flat_number ( from, head.tile_col_log + head.tile_row_log );

	}

	flat_even ( from );

	int64_t at = from.at >> 3;

	if ( from.over || first != of.tiles_read || last < first || last >= count ) {

		why = stock::text ( "the tiles of an AV1 frame are out of order" );
		return false;

	}

	stock::list < av1_tile_bytes > parts;

	for ( int32_t i = first; i <= last; i++ ) {

		int64_t part = size - at;

		if ( i < last ) {

			if ( part < head.tile_size_bytes ) {

				why = stock::text ( "an AV1 frame ends before its last tile" );
				return false;

			}

			part = 1;

			for ( int32_t k = 0; k < head.tile_size_bytes; k++ )
				part += static_cast < int64_t > ( bytes [ at++ ] ) << ( k * 8 );

		}

		if ( part <= 0 || part > size - at ) {

			why = stock::text ( "a tile of an AV1 frame is longer than the frame" );
			return false;

		}

		parts.push ( av1_tile_bytes { bytes + at, part } );
		at += part;

	}

	int32_t lanes = stock::clamp ( on.count + 1, 1, last - first + 1 );

	while ( of.tiles.count ( ) < lanes )
		of.tiles.push ( stock::create < av1_tile > ( stock::memory_tag::DATA ) );

	for ( int32_t i = 0; i < lanes; i++ )
		of.tiles [ i ]->problem = nullptr;

	jobs::parallel_for ( on, lanes, 1, [ & ] ( const jobs::piece& piece ) {

		for ( int64_t lane = piece.begin; lane < piece.end; lane++ ) {

			av1_tile& tile = *of.tiles [ lane ];

			for ( int32_t i = first + static_cast < int32_t > ( lane ); i <= last && !tile.problem; i += lanes ) {

				av1_tile_open ( of, tile, parts [ i - first ].bytes, parts [ i - first ].size, i );
				av1_tile_run ( of, tile );

				if ( i == head.tile_kept && head.keep_chances )
					av1_chances_keep ( of.frames [ of.now ].chances, tile.chances );

			}

		}

	} );

	for ( int32_t i = 0; i < lanes; i++ )
		if ( of.tiles [ i ]->problem ) {

			why = stock::text ( of.tiles [ i ]->problem );
			return false;

		}

	of.tiles_read = last + 1;

	if ( of.tiles_read < count )
		return true;

	of.head_seen = false;
	av1_frame_finish ( of, on );
	av1_frame_store ( of );

	if ( head.show )
		shown = av1_frame_show ( of, of.frames [ of.now ].picture, head.grain, on );

	return true;

}

void films::av1_chances_keep ( av1_chances& to, const av1_chances& from ) {

	const int64_t count = sizeof ( av1_chances ) / sizeof ( uint16_t );

	to = from;

	uint16_t* all = reinterpret_cast < uint16_t* > ( &to );

	for ( int64_t i = 0; i + 1 < count; i++ )
		if ( all [ i ] == AV1_CHANCE_TOP )
			all [ i + 1 ] = 0;

}

void films::av1_frame_finish ( av1_decoder& of, jobs::pool& on ) {

	const av1_head& head = of.head;
	av1_frame& now = of.frames [ of.now ];
	raw_picture* before = &now.picture;
	raw_picture* clean = before;

	if ( head.smooth [ 0 ] || head.smooth [ 1 ] )
		av1_smooth_frame ( of, on );

	if ( head.dering ) {

		av1_picture_make ( of, of.dered, head.width );
		av1_dering_frame ( of, *before, of.dered, on );
		clean = &of.dered;

	}

	if ( head.wide != head.width ) {

		bool apart = before != clean && head.mends;

		av1_picture_make ( of, of.grown [ 0 ], head.wide );
		av1_grow ( of, *clean, of.grown [ 0 ], on );
		clean = &of.grown [ 0 ];

		if ( apart ) {

			av1_picture_make ( of, of.grown [ 1 ], head.wide );
			av1_grow ( of, *before, of.grown [ 1 ], on );

		}

		before = apart ? &of.grown [ 1 ] : clean;

	}

	if ( head.mends ) {

		av1_picture_make ( of, of.mended, head.wide );
		av1_mend_frame ( of, *before, *clean, of.mended, on );
		clean = &of.mended;

	}

	if ( clean != &now.picture )
		stock::swap ( now.picture, *clean );

	for ( int32_t plane = 1; of.sequence.gray && plane < 3; plane++ )
		now.picture.planes [ plane ].fill ( now.picture.planes [ plane ].count ( ), static_cast < uint16_t > ( 1 << ( of.sequence.depth - 1 ) ) );

}

void films::av1_frame_store ( av1_decoder& of ) {

	const av1_head& head = of.head;

	av1_past_keep ( of );

	for ( int32_t i = 0; i < AV1_SLOTS; i++ )
		if ( ( head.refresh >> i ) & 1u )
			of.slots [ i ] = of.now;

	if ( head.kind == av1_kind::KEY && head.show )
		of.broken = false;

}

const films::raw_picture* films::av1_frame_show ( av1_decoder& of, const raw_picture& from, const av1_grain& grain, jobs::pool& on ) {

	if ( !grain.on )
		return &from;

	int32_t height = of.head.height;

	of.head.height = from.height;
	av1_picture_make ( of, of.noisy, from.width );
	of.head.height = height;
	av1_grain_add ( of, grain, from, of.noisy, on );

	if ( of.sequence.gray )
		for ( int32_t plane = 1; plane < 3; plane++ )
			of.noisy.planes [ plane ].fill ( of.noisy.planes [ plane ].count ( ), static_cast < uint16_t > ( 1 << ( from.depth - 1 ) ) );

	return &of.noisy;

}