#include "films/vp9/decoding/decoding.h"
#include "films/vp9/blocks/blocks.h"
#include "films/vp9/heading/heading.h"
#include "films/vp9/levels/levels.h"
#include "films/vp9/shifting/shifting.h"
#include "films/vp9/smoothing/smoothing.h"
#include "films/vp9/tables/tables.h"
#include "jobs/loops/loops.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/memory/allocator/allocator.h"

bool films::vp9_begins ( uint8_t first ) {

	int32_t skip = ( first & 0x30 ) == 0x30 ? 1 : 0;

	return ( first >> 6 ) == 2 && ( ( first << skip ) & 0x0C ) == 0;

}

films::vp9_decoder* films::vp9_open ( ) {

	vp9_decoder* out = stock::create < vp9_decoder > ( stock::memory_tag::DATA );

	vp9_levels_start ( *out );

	return out;

}

void films::vp9_close ( vp9_decoder* of ) {

	if ( !of )
		return;

	for ( vp9_tile* one : of->tiles )
		stock::destroy ( one );

	stock::destroy ( of );

}

void films::vp9_packet_split ( const uint8_t* bytes, int64_t size, vp9_packet& out ) {

	out = vp9_packet { };

	if ( size <= 0 )
		return;

	uint8_t mark = bytes [ size - 1 ];
	int32_t count = ( mark & 7 ) + 1;
	int32_t width = ( ( mark >> 3 ) & 3 ) + 1;
	int64_t index = 2 + count * width;

	if ( ( mark >> 5 ) != VP9_INDEX_MARK || size < index || bytes [ size - index ] != mark ) {

		out.bytes [ 0 ] = bytes;
		out.sizes [ 0 ] = size;
		out.count = 1;
		return;

	}

	const uint8_t* at = bytes + size - index + 1;
	int64_t used = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		int64_t part = 0;

		for ( int32_t k = 0; k < width; k++ )
			part |= static_cast < int64_t > ( *at++ ) << ( k * 8 );

		if ( part == 0 )
			continue;

		out.bytes [ out.count ] = bytes + used;
		out.sizes [ out.count++ ] = stock::min ( part, size - index - used );
		used += part;

		if ( used >= size - index )
			return;

	}

}

const films::raw_picture* films::vp9_decode ( vp9_decoder& of, const uint8_t* bytes, int64_t size, jobs::pool& on, stock::text& why ) {

	vp9_packet packet;
	int32_t shown = -1;

	vp9_packet_split ( bytes, size, packet );

	for ( int32_t i = 0; i < packet.count; i++ )
		if ( packet.sizes [ i ] > 0 && !vp9_frame_decode ( of, packet.bytes [ i ], packet.sizes [ i ], on, shown, why ) ) {

			of.broken = true;
			return nullptr;

		}

	return shown >= 0 ? &of.pictures [ shown ] : nullptr;

}

bool films::vp9_frame_decode ( vp9_decoder& of, const uint8_t* bytes, int64_t size, jobs::pool& on, int32_t& shown, stock::text& why ) {

	int64_t used = 0;

	if ( !vp9_head_read ( of, bytes, size, used, why ) )
		return false;

	if ( of.head.repeat ) {

		shown = of.slots [ of.head.repeated ];

		if ( shown < 0 )
			why = stock::text ( "a VP9 frame shows a frame that is missing" );

		return shown >= 0;

	}

	if ( !vp9_changes_read ( of, bytes + used, of.head.head_size, why ) )
		return false;

	used += of.head.head_size;
	vp9_room_make ( of );
	vp9_picture_make ( of );
	vp9_quants_make ( of );

	for ( int32_t i = 0; i < 3; i++ ) {

		of.scales [ i ] = vp9_scale { };

		if ( of.head.intra )
			continue;

		int32_t from = of.slots [ of.head.refs [ i ] ];

		if ( vp9_scale_set ( of.pictures [ of.now ], of.pictures [ from ], of.scales [ i ] ) )
			of.scales [ i ].picture = from;

	}

	if ( !vp9_tiles_read ( of, bytes + used, size - used, on, why ) ) {

		of.last_shown = false;
		return false;

	}

	if ( of.head.smooth > 0 )
		vp9_smooth_frame ( of, on );

	vp9_frame_end ( of );
	of.broken = false;

	if ( of.head.show )
		shown = of.now;

	return true;

}

void films::vp9_room_make ( vp9_decoder& of ) {

	const vp9_head& head = of.head;
	bool same = head.width == of.last_width && head.height == of.last_height;

	of.use_before = same && of.last_shown && !head.safe && !head.intra;

	if ( !same ) {

		of.cols = ( head.width + 7 ) >> 3;
		of.rows = ( head.height + 7 ) >> 3;

		int32_t cells = of.cols * of.rows;
		int32_t across = ( of.cols + 7 ) & ~7;

		of.blocks.fill ( cells, vp9_block { } );
		of.blocks_before.fill ( cells, vp9_block { } );
		of.grid.fill ( cells, 0 );
		of.grid_before.fill ( cells, 0 );
		of.segments.fill ( cells, static_cast < uint8_t > ( 0 ) );
		of.segments_before.fill ( cells, static_cast < uint8_t > ( 0 ) );
		of.above_partition.fill ( across, static_cast < uint8_t > ( 0 ) );
		of.above_same.fill ( across, static_cast < uint8_t > ( 0 ) );

		for ( stock::list < uint8_t >& one : of.above_full )
			one.fill ( across * 2, static_cast < uint8_t > ( 0 ) );

	}

	of.last_width = head.width;
	of.last_height = head.height;
	of.last_shown = head.show;
	stock::bytes_zero ( of.above_partition.data ( ), of.above_partition.count ( ) );
	stock::bytes_zero ( of.above_same.data ( ), of.above_same.count ( ) );

	for ( stock::list < uint8_t >& one : of.above_full )
		stock::bytes_zero ( one.data ( ), one.count ( ) );

}

void films::vp9_picture_make ( vp9_decoder& of ) {

	for ( int32_t i = 0; i < VP9_PICTURES; i++ ) {

		bool used = false;

		for ( int32_t slot : of.slots )
			used = used || slot == i;

		if ( !used ) {

			of.now = i;
			break;

		}

	}

	raw_picture& now = of.pictures [ of.now ];
	const vp9_kept& kept = of.kept;
	bool same = now.width == of.head.width && now.height == of.head.height && now.across == kept.across && now.down == kept.down;

	now.width = of.head.width;
	now.height = of.head.height;
	now.across = kept.across;
	now.down = kept.down;
	now.depth = kept.depth;
	now.space = kept.space;
	now.full = kept.full;

	for ( int32_t plane = 0; !same && plane < 3; plane++ ) {

		int32_t wide = ( ( now.width + 63 ) & ~63 ) >> ( plane > 0 ? now.across : 0 );
		int32_t high = ( ( now.height + 63 ) & ~63 ) >> ( plane > 0 ? now.down : 0 );

		now.strides [ plane ] = wide;
		now.planes [ plane ].fill ( static_cast < int64_t > ( wide ) * high, static_cast < uint16_t > ( 0 ) );

	}

}

void films::vp9_quants_make ( vp9_decoder& of ) {

	const vp9_head& head = of.head;
	int32_t row = ( of.kept.depth - 8 ) >> 1;

	for ( int32_t s = 0; s < VP9_SEGMENTS; s++ ) {

		int32_t base = head.quant;

		if ( vp9_feature ( of, s, VP9_FEATURE_QUANT ) )
			base = stock::clamp ( of.kept.values [ s ] [ VP9_FEATURE_QUANT ] + ( of.kept.absolute ? 0 : base ), 0, 255 );

		of.quants [ s ] [ 0 ] [ 0 ] = vp9_quant_dc [ row ] [ stock::clamp ( base + head.quant_y_dc, 0, 255 ) ];
		of.quants [ s ] [ 0 ] [ 1 ] = vp9_quant_ac [ row ] [ base ];
		of.quants [ s ] [ 1 ] [ 0 ] = vp9_quant_dc [ row ] [ stock::clamp ( base + head.quant_uv_dc, 0, 255 ) ];
		of.quants [ s ] [ 1 ] [ 1 ] = vp9_quant_ac [ row ] [ stock::clamp ( base + head.quant_uv_ac, 0, 255 ) ];

	}

}

int32_t films::vp9_tile_start ( int32_t at, int32_t cells, int32_t log ) {

	return stock::min ( ( ( at * ( ( cells + 7 ) >> 3 ) ) >> log ) << 3, cells );

}

bool films::vp9_tiles_read ( vp9_decoder& of, const uint8_t* bytes, int64_t size, jobs::pool& on, stock::text& why ) {

	vp9_tile_bytes parts [ VP9_COLUMNS_MOST * VP9_ROWS_MOST ];
	int32_t columns = 1 << of.head.columns;
	int32_t count = columns << of.head.rows;
	int64_t at = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		int64_t part = size - at;

		if ( i < count - 1 ) {

			if ( part < VP9_TILE_HEAD ) {

				why = stock::text ( "a VP9 frame ends before its last part" );
				return false;

			}

			const uint8_t* head = bytes + at;

			part = ( static_cast < int64_t > ( head [ 0 ] ) << 24 ) | ( head [ 1 ] << 16 ) | ( head [ 2 ] << 8 ) | head [ 3 ];
			at += VP9_TILE_HEAD;

		}

		if ( part <= 0 || part > size - at ) {

			why = stock::text ( "a part of a VP9 frame is longer than the frame" );
			return false;

		}

		parts [ i ].bytes = bytes + at;
		parts [ i ].size = part;
		at += part;

	}

	while ( of.tiles.count ( ) < columns )
		of.tiles.push ( stock::create < vp9_tile > ( stock::memory_tag::DATA ) );

	jobs::parallel_for ( on, columns, 1, [ & ] ( const jobs::piece& part ) {

		for ( int64_t i = part.begin; i < part.end; i++ )
			vp9_column_read ( of, *of.tiles [ i ], parts, static_cast < int32_t > ( i ) );

	} );

	for ( int32_t i = 0; i < columns; i++ )
		if ( of.tiles [ i ]->problem ) {

			why = stock::text ( of.tiles [ i ]->problem );
			return false;

		}

	return true;

}

void films::vp9_column_read ( vp9_decoder& of, vp9_tile& tile, const vp9_tile_bytes* parts, int32_t column ) {

	int32_t columns = 1 << of.head.columns;

	tile.counts = vp9_counts { };
	tile.problem = nullptr;
	tile.col_start = vp9_tile_start ( column, of.cols, of.head.columns );
	tile.col_end = vp9_tile_start ( column + 1, of.cols, of.head.columns );
	stock::bytes_zero ( tile.levels, sizeof ( tile.levels ) );

	for ( int32_t line = 0; line < 1 << of.head.rows; line++ ) {

		const vp9_tile_bytes& part = parts [ line * columns + column ];
		int32_t end = vp9_tile_start ( line + 1, of.rows, of.head.rows );

		if ( !vp9_bits_open ( tile.bits, part.bytes, part.size ) ) {

			tile.problem = "a part of a VP9 frame does not start as it should";
			return;

		}

		for ( int32_t row = vp9_tile_start ( line, of.rows, of.head.rows ); row < end; row += 8 ) {

			stock::bytes_zero ( tile.left_full, sizeof ( tile.left_full ) );
			stock::bytes_zero ( tile.left_partition, sizeof ( tile.left_partition ) );
			stock::bytes_zero ( tile.left_same, sizeof ( tile.left_same ) );

			for ( int32_t col = tile.col_start; col < tile.col_end; col += 8 )
				vp9_square_read ( of, tile, row, col, VP9_BLOCK_64X64 );

			if ( tile.problem )
				return;

		}

	}

}

void films::vp9_frame_end ( vp9_decoder& of ) {

	const vp9_head& head = of.head;

	if ( !head.safe && !head.still ) {

		vp9_counts& counts = of.tiles [ 0 ]->counts;
		vp9_chances after = of.saved [ head.context ];

		for ( int32_t i = 1; i < 1 << head.columns; i++ )
			vp9_counts_add ( counts, of.tiles [ i ]->counts );

		vp9_adapt_levels ( after, counts, !head.intra && of.last_key ? VP9_LEVEL_SHARE_KEY : VP9_LEVEL_SHARE );

		if ( head.intra )
			stock::bytes_copy ( of.chances.coefs, after.coefs, sizeof ( after.coefs ) );
		else {

			vp9_adapt_modes ( after, counts, head.filter == VP9_FILTER_PICKED, head.tx == VP9_SIZE_PICKED, head.fine_moves );
			of.chances = after;

		}

	}

	if ( head.keep )
		of.saved [ head.context ] = of.chances;

	if ( head.segments && head.segment_map )
		stock::swap ( of.segments, of.segments_before );

	stock::swap ( of.blocks, of.blocks_before );
	stock::swap ( of.grid, of.grid_before );
	of.last_key = head.key;

	for ( int32_t i = 0; i < VP9_SLOTS; i++ )
		if ( ( head.refresh >> i ) & 1u )
			of.slots [ i ] = of.now;

}