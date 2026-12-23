#include "films/av1/choosing/choosing.h"
#include "films/av1/blocks/blocks.h"
#include "films/av1/pairing/pairing.h"
#include "films/av1/tables/shapes/shapes.h"
#include "films/av1/vectors/vectors.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

void films::av1_choose_key ( av1_decoder& of, av1_tile& tile ) {

	av1_block& now = *tile.now;

	av1_segment_set ( of, tile, true );
	av1_skip_read ( of, tile );
	av1_segment_set ( of, tile, false );
	tile.lossless = of.head.lossless [ now.segment ];
	av1_dering_read ( of, tile );
	av1_steps_read ( of, tile );
	tile.copied = of.head.copies && av1_flag ( tile.bits, tile.chances.copying );

	if ( !tile.copied ) {

		av1_choose_still ( of, tile, true );
		return;

	}

	now.inter = true;
	now.filters [ 0 ] = AV1_FILTER_BILINEAR;
	now.filters [ 1 ] = AV1_FILTER_BILINEAR;
	av1_stack_make ( of, tile );
	av1_moves_set ( of, tile, 0 );

}

void films::av1_choose ( av1_decoder& of, av1_tile& tile ) {

	av1_block& now = *tile.now;

	av1_segment_set ( of, tile, true );

	bool fixed = av1_feature ( of, now.segment, AV1_FEATURE_SKIP ) || av1_feature ( of, now.segment, AV1_FEATURE_REF ) || av1_feature ( of, now.segment, AV1_FEATURE_GLOBAL );

	if ( of.head.skip_pairs && !fixed && tile.wide > 1 && tile.high > 1 )
		now.skip_pair = av1_flag ( tile.bits, tile.chances.skip_pair [ ( tile.above && tile.above->skip_pair ? 1 : 0 ) + ( tile.left && tile.left->skip_pair ? 1 : 0 ) ] );

	if ( now.skip_pair )
		now.skip = true;
	else
		av1_skip_read ( of, tile );

	av1_segment_set ( of, tile, false );
	tile.lossless = of.head.lossless [ now.segment ];
	av1_dering_read ( of, tile );
	av1_steps_read ( of, tile );

	if ( now.skip_pair )
		now.inter = true;
	else if ( av1_feature ( of, now.segment, AV1_FEATURE_REF ) )
		now.inter = of.kept.values [ now.segment ] [ AV1_FEATURE_REF ] != 0;
	else if ( av1_feature ( of, now.segment, AV1_FEATURE_GLOBAL ) )
		now.inter = true;
	else {

		bool above = tile.above && tile.above->refs [ 0 ] <= 0;
		bool left = tile.left && tile.left->refs [ 0 ] <= 0;
		int32_t near = 0;

		if ( tile.above && tile.left )
			near = above && left ? 3 : above || left ? 1 : 0;
		else
			near = above || left ? 2 : 0;

		now.inter = av1_flag ( tile.bits, tile.chances.is_inter [ near ] );

	}

	if ( now.inter )
		av1_pair_read ( of, tile );
	else
		av1_choose_still ( of, tile, false );

}

int32_t films::av1_tilt_read ( av1_tile& tile, int32_t mode ) {

	if ( tile.now->size < AV1_BLOCK_8X8 || mode < AV1_MODE_DOWN || mode > AV1_MODE_TILTED )
		return 0;

	return av1_take ( tile.bits, tile.chances.tilt [ mode - AV1_MODE_DOWN ], 7 ) - AV1_TILT_MOST;

}

bool films::av1_shares ( const av1_decoder& of, const av1_tile& tile ) {

	if ( tile.lossless )
		return av1_plane_size [ tile.now->size ] [ of.sequence.across ] [ of.sequence.down ] == AV1_BLOCK_4X4;

	return stock::max ( tile.wide, tile.high ) <= 8;

}

void films::av1_choose_still ( const av1_decoder& of, av1_tile& tile, bool key ) {

	av1_block& now = *tile.now;
	av1_chances& chances = tile.chances;

	if ( key ) {

		int32_t above = av1_mode_groups [ tile.above ? tile.above->mode : 0 ];
		int32_t left = av1_mode_groups [ tile.left ? tile.left->mode : 0 ];

		now.mode = static_cast < uint8_t > ( av1_take ( tile.bits, chances.key_mode [ above ] [ left ], 13 ) );

	} else
		now.mode = static_cast < uint8_t > ( av1_take ( tile.bits, chances.mode [ av1_size_group [ now.size ] ], 13 ) );

	tile.tilt [ 0 ] = av1_tilt_read ( tile, now.mode );
	tile.tilt [ 1 ] = 0;

	if ( tile.has_color ) {

		if ( av1_shares ( of, tile ) )
			now.color_mode = static_cast < uint8_t > ( av1_take ( tile.bits, chances.color_mode_shared [ now.mode ], 14 ) );
		else
			now.color_mode = static_cast < uint8_t > ( av1_take ( tile.bits, chances.color_mode [ now.mode ], 13 ) );

		if ( now.color_mode == AV1_MODE_SHARED )
			av1_share_read ( tile );

		tile.tilt [ 1 ] = av1_tilt_read ( tile, now.color_mode );

	}

	if ( of.head.screen && now.size >= AV1_BLOCK_8X8 && tile.wide <= 16 && tile.high <= 16 )
		av1_palettes_read ( of, tile );

	if ( of.sequence.filled && now.mode == AV1_MODE_FLAT && !now.colors [ 0 ] && tile.wide <= 8 && tile.high <= 8 )
		if ( av1_flag ( tile.bits, chances.filled [ now.size ] ) )
			tile.filled = av1_take ( tile.bits, chances.filled_mode, 5 );

}

void films::av1_share_read ( av1_tile& tile ) {

	int32_t signs = av1_take ( tile.bits, tile.chances.share_signs, 8 ) + 1;
	int32_t first = signs / 3;
	int32_t second = signs % 3;

	tile.share [ 0 ] = first ? 1 + av1_take ( tile.bits, tile.chances.share [ ( first - 1 ) * 3 + second ], 16 ) : 0;
	tile.share [ 1 ] = second ? 1 + av1_take ( tile.bits, tile.chances.share [ ( second - 1 ) * 3 + first ], 16 ) : 0;

	if ( first == 1 )
		tile.share [ 0 ] = -tile.share [ 0 ];

	if ( second == 1 )
		tile.share [ 1 ] = -tile.share [ 1 ];

}

void films::av1_palettes_read ( const av1_decoder& of, av1_tile& tile ) {

	av1_block& now = *tile.now;
	av1_chances& chances = tile.chances;
	int32_t size = av1_wide_log [ now.size ] + av1_high_log [ now.size ] - 2;

	if ( now.mode == AV1_MODE_FLAT ) {

		int32_t near = ( tile.above && tile.above->colors [ 0 ] ? 1 : 0 ) + ( tile.left && tile.left->colors [ 0 ] ? 1 : 0 );

		if ( av1_flag ( tile.bits, chances.palette [ size ] [ near ] ) ) {

			int32_t count = av1_take ( tile.bits, chances.palette_size [ 0 ] [ size ], 7 ) + 2;

			av1_palette_read ( of, tile, 0, count );
			now.colors [ 0 ] = static_cast < uint8_t > ( count );

		}

	}

	if ( tile.has_color && now.color_mode == AV1_MODE_FLAT && av1_flag ( tile.bits, chances.palette_uv [ now.colors [ 0 ] ? 1 : 0 ] ) ) {

		int32_t count = av1_take ( tile.bits, chances.palette_size [ 1 ] [ size ], 7 ) + 2;

		av1_palette_read ( of, tile, 1, count );
		av1_palette_read_last ( of, tile, count );
		now.colors [ 1 ] = static_cast < uint8_t > ( count );

	}

}

int32_t films::av1_palette_near ( const av1_tile& tile, int32_t kind, uint16_t* out ) {

	const uint16_t* above = tile.above_colors [ kind ].data ( ) + tile.col * 8;
	const uint16_t* left = tile.left_colors [ kind ] [ tile.row & 31 ];
	int32_t above_count = tile.above && ( tile.row & 15 ) ? tile.above->colors [ kind ] : 0;
	int32_t left_count = tile.left ? tile.left->colors [ kind ] : 0;
	int32_t count = 0;

	while ( above_count > 0 || left_count > 0 ) {

		bool from_left = above_count == 0 || ( left_count > 0 && *left < *above );
		uint16_t value = from_left ? *left : *above;

		if ( from_left ) {

			left++;
			left_count--;

		} else {

			above++;
			above_count--;

		}

		if ( count == 0 || out [ count - 1 ] != value )
			out [ count++ ] = value;

	}

	return count;

}

void films::av1_palette_read ( const av1_decoder& of, av1_tile& tile, int32_t kind, int32_t count ) {

	uint16_t near [ AV1_PALETTE_NEAR ] = { };
	uint16_t* to = tile.palette [ kind ];
	av1_bits& bits = tile.bits;
	int32_t depth = of.sequence.depth;
	int32_t most = ( 1 << depth ) - 1;
	int32_t near_count = av1_palette_near ( tile, kind, near );
	int32_t at = 0;
	int32_t width = 0;

	for ( int32_t i = 0; i < near_count && at < count; i++ )
		if ( av1_bit ( bits ) )
			to [ at++ ] = near [ i ];

	if ( at < count )
		to [ at++ ] = static_cast < uint16_t > ( av1_number ( bits, depth ) );

	if ( at < count )
		width = depth - 3 + av1_number ( bits, 2 );

	while ( at < count ) {

		int32_t step = av1_number ( bits, width ) + ( kind ? 0 : 1 );
		int32_t value = stock::min ( to [ at - 1 ] + step, most );
		int32_t room = most + ( kind ? 1 : 0 ) - value;

		to [ at++ ] = static_cast < uint16_t > ( value );
		width = stock::min ( width, room < 2 ? 0 : 32 - __builtin_clz ( static_cast < uint32_t > ( room - 1 ) ) );

	}

	for ( int32_t i = 1; i < count; i++ )
		for ( int32_t k = i; k > 0 && to [ k ] < to [ k - 1 ]; k-- )
			stock::swap ( to [ k ], to [ k - 1 ] );

}

void films::av1_palette_read_last ( const av1_decoder& of, av1_tile& tile, int32_t count ) {

	uint16_t* to = tile.palette [ 2 ];
	av1_bits& bits = tile.bits;
	int32_t depth = of.sequence.depth;

	if ( !av1_bit ( bits ) ) {

		for ( int32_t i = 0; i < count; i++ )
			to [ i ] = static_cast < uint16_t > ( av1_number ( bits, depth ) );

		return;

	}

	int32_t width = depth - 4 + av1_number ( bits, 2 );
	int32_t value = av1_number ( bits, depth );

	to [ 0 ] = static_cast < uint16_t > ( value );

	for ( int32_t i = 1; i < count; i++ ) {

		int32_t step = av1_number ( bits, width );

		if ( step && av1_bit ( bits ) )
			step = -step;

		value = ( value + step ) & ( ( 1 << depth ) - 1 );
		to [ i ] = static_cast < uint16_t > ( value );

	}

}

void films::av1_palette_map ( const av1_decoder& of, av1_tile& tile ) {

	const av1_block& now = *tile.now;
	int32_t wide = tile.wide * 4;
	int32_t high = tile.high * 4;
	int32_t seen_wide = stock::min ( wide, ( of.head.cols - tile.col ) * 4 );
	int32_t seen_high = stock::min ( high, ( of.head.rows - tile.row ) * 4 );

	if ( now.colors [ 0 ] )
		av1_palette_map_read ( tile, 0, wide, high, seen_wide, seen_high );

	if ( !now.colors [ 1 ] )
		return;

	int32_t more_wide = wide >> of.sequence.across < 4 ? 2 : 0;
	int32_t more_high = high >> of.sequence.down < 4 ? 2 : 0;

	av1_palette_map_read ( tile, 1, ( wide >> of.sequence.across ) + more_wide, ( high >> of.sequence.down ) + more_high, ( seen_wide >> of.sequence.across ) + more_wide, ( seen_high >> of.sequence.down ) + more_high );

}

void films::av1_palette_map_read ( av1_tile& tile, int32_t kind, int32_t wide, int32_t high, int32_t seen_wide, int32_t seen_high ) {

	uint8_t* map = tile.palette_map [ kind ];
	int32_t count = tile.now->colors [ kind ];
	uint16_t ( &chances ) [ 5 ] [ 9 ] = tile.chances.palette_color [ kind ] [ count - 2 ];

	map [ 0 ] = static_cast < uint8_t > ( av1_number_below ( tile.bits, count ) );

	for ( int32_t i = 1; i < seen_wide + seen_high - 1; i++ )
		for ( int32_t col = stock::min ( i, seen_wide - 1 ); col >= stock::max ( 0, i - seen_high + 1 ); col-- ) {

			uint8_t order [ 8 ] = { };
			uint8_t* at = map + ( i - col ) * 64 + col;
			int32_t near = av1_palette_order ( at, i > col, col > 0, order );

			*at = order [ av1_take ( tile.bits, chances [ near ], count ) ];

		}

	for ( int32_t row = 0; row < seen_high && seen_wide < wide; row++ )
		stock::bytes_fill ( map + row * 64 + seen_wide, map [ row * 64 + seen_wide - 1 ], wide - seen_wide );

	for ( int32_t row = seen_high; row < high; row++ )
		stock::bytes_copy ( map + row * 64, map + ( seen_high - 1 ) * 64, wide );

}

int32_t films::av1_palette_order ( const uint8_t* at, bool up, bool back, uint8_t* order ) {

	uint8_t scores [ 8 ] = { };

	for ( int32_t i = 0; i < 8; i++ )
		order [ i ] = static_cast < uint8_t > ( i );

	if ( back )
		scores [ at [ -1 ] ] += 2;

	if ( up && back )
		scores [ at [ -65 ] ] += 1;

	if ( up )
		scores [ at [ -64 ] ] += 2;

	for ( int32_t i = 0; i < 3; i++ ) {

		int32_t best = i;

		for ( int32_t k = i + 1; k < 8; k++ )
			if ( scores [ k ] > scores [ best ] )
				best = k;

		uint8_t score = scores [ best ];
		uint8_t color = order [ best ];

		for ( int32_t k = best; k > i; k-- ) {

			scores [ k ] = scores [ k - 1 ];
			order [ k ] = order [ k - 1 ];

		}

		scores [ i ] = score;
		order [ i ] = color;

	}

	return av1_palette_contexts [ stock::min ( scores [ 0 ] + scores [ 1 ] * 2 + scores [ 2 ] * 2, 8 ) ];

}