#include "films/av1/pairing/pairing.h"
#include "films/av1/tables/shapes/shapes.h"
#include "films/av1/vectors/vectors.h"
#include "stock/essentials/basics/basics.h"

void films::av1_pair_read ( av1_decoder& of, av1_tile& tile ) {

	av1_block& now = *tile.now;

	av1_refs_read ( of, tile );
	av1_stack_make ( of, tile );
	now.mode = static_cast < uint8_t > ( av1_mode_read ( of, tile ) );
	av1_moves_set ( of, tile, av1_which_read ( tile ) );
	av1_blend_read ( of, tile );
	av1_motion_read ( of, tile );
	av1_pair_kind_read ( of, tile );
	av1_filters_read ( of, tile );

}

int32_t films::av1_refs_near ( const av1_tile& tile, uint32_t refs ) {

	const av1_block* near [ 2 ] = { tile.above, tile.left };
	int32_t count = 0;

	for ( const av1_block* from : near )
		for ( int32_t i = 0; from && i < 2; i++ )
			if ( from->refs [ i ] > 0 && ( refs >> from->refs [ i ] ) & 1u )
				count++;

	return count;

}

int32_t films::av1_refs_weigh ( const av1_tile& tile, uint32_t first, uint32_t second ) {

	int32_t a = av1_refs_near ( tile, first );
	int32_t b = av1_refs_near ( tile, second );

	return a < b ? 0 : a == b ? 1 : 2;

}

int32_t films::av1_ref_read_first ( av1_tile& tile ) {

	av1_chances& chances = tile.chances;

	if ( av1_flag ( tile.bits, chances.pair_ref [ av1_refs_weigh ( tile, 0x06, 0x18 ) ] [ 0 ] ) )
		return av1_flag ( tile.bits, chances.pair_ref [ av1_refs_weigh ( tile, 0x08, 0x10 ) ] [ 2 ] ) ? AV1_GOLDEN : AV1_LAST3;

	return av1_flag ( tile.bits, chances.pair_ref [ av1_refs_weigh ( tile, 0x02, 0x04 ) ] [ 1 ] ) ? AV1_LAST2 : AV1_LAST;

}

int32_t films::av1_ref_read_back ( av1_tile& tile ) {

	av1_chances& chances = tile.chances;

	if ( av1_flag ( tile.bits, chances.pair_back [ av1_refs_weigh ( tile, 0x60, 0x80 ) ] [ 0 ] ) )
		return AV1_FAR;

	return av1_flag ( tile.bits, chances.pair_back [ av1_refs_weigh ( tile, 0x20, 0x40 ) ] [ 1 ] ) ? AV1_BACK2 : AV1_BACK;

}

int32_t films::av1_ref_read ( av1_tile& tile ) {

	av1_chances& chances = tile.chances;

	if ( av1_flag ( tile.bits, chances.single_ref [ av1_refs_weigh ( tile, 0x1E, 0xE0 ) ] [ 0 ] ) ) {

		if ( av1_flag ( tile.bits, chances.single_ref [ av1_refs_weigh ( tile, 0x60, 0x80 ) ] [ 1 ] ) )
			return AV1_FAR;

		return av1_flag ( tile.bits, chances.single_ref [ av1_refs_weigh ( tile, 0x20, 0x40 ) ] [ 5 ] ) ? AV1_BACK2 : AV1_BACK;

	}

	if ( av1_flag ( tile.bits, chances.single_ref [ av1_refs_weigh ( tile, 0x06, 0x18 ) ] [ 2 ] ) )
		return av1_flag ( tile.bits, chances.single_ref [ av1_refs_weigh ( tile, 0x08, 0x10 ) ] [ 4 ] ) ? AV1_GOLDEN : AV1_LAST3;

	return av1_flag ( tile.bits, chances.single_ref [ av1_refs_weigh ( tile, 0x02, 0x04 ) ] [ 3 ] ) ? AV1_LAST2 : AV1_LAST;

}

void films::av1_refs_read_one_way ( av1_tile& tile ) {

	av1_block& now = *tile.now;
	av1_chances& chances = tile.chances;

	now.refs [ 0 ] = AV1_LAST;
	now.refs [ 1 ] = AV1_LAST2;

	if ( av1_flag ( tile.bits, chances.one_way_ref [ av1_refs_weigh ( tile, 0x1E, 0xE0 ) ] [ 0 ] ) ) {

		now.refs [ 0 ] = AV1_BACK;
		now.refs [ 1 ] = AV1_FAR;

	} else if ( av1_flag ( tile.bits, chances.one_way_ref [ av1_refs_weigh ( tile, 0x04, 0x18 ) ] [ 1 ] ) )
		now.refs [ 1 ] = av1_flag ( tile.bits, chances.one_way_ref [ av1_refs_weigh ( tile, 0x08, 0x10 ) ] [ 2 ] ) ? AV1_GOLDEN : AV1_LAST3;

}

int32_t films::av1_near_paired ( const av1_tile& tile ) {

	const av1_block* above = tile.above;
	const av1_block* left = tile.left;

	if ( !above && !left )
		return 1;

	if ( !above || !left ) {

		const av1_block* one = above ? above : left;

		return one->refs [ 1 ] > 0 ? 3 : av1_ref_back ( one->refs [ 0 ] ) ? 1 : 0;

	}

	bool above_pair = above->refs [ 1 ] > 0;
	bool left_pair = left->refs [ 1 ] > 0;

	if ( above_pair && left_pair )
		return 4;

	if ( !above_pair && !left_pair )
		return av1_ref_back ( above->refs [ 0 ] ) != av1_ref_back ( left->refs [ 0 ] ) ? 1 : 0;

	int32_t single = above_pair ? left->refs [ 0 ] : above->refs [ 0 ];

	return 2 + ( av1_ref_back ( single ) || single <= 0 ? 1 : 0 );

}

int32_t films::av1_near_way ( const av1_tile& tile ) {

	const av1_block* above = tile.above;
	const av1_block* left = tile.left;
	bool above_inter = above && above->refs [ 0 ] > 0;
	bool left_inter = left && left->refs [ 0 ] > 0;
	bool above_pair = above && above->refs [ 1 ] > 0;
	bool left_pair = left && left->refs [ 1 ] > 0;
	bool above_one = above_pair && av1_ref_back ( above->refs [ 0 ] ) == av1_ref_back ( above->refs [ 1 ] );
	bool left_one = left_pair && av1_ref_back ( left->refs [ 0 ] ) == av1_ref_back ( left->refs [ 1 ] );

	if ( above_inter && left_inter ) {

		int32_t same = av1_ref_back ( above->refs [ 0 ] ) == av1_ref_back ( left->refs [ 0 ] ) ? 1 : 0;

		if ( !above_pair && !left_pair )
			return 1 + 2 * same;

		if ( !above_pair )
			return left_one ? 3 + same : 1;

		if ( !left_pair )
			return above_one ? 3 + same : 1;

		if ( !above_one && !left_one )
			return 0;

		if ( !above_one || !left_one )
			return 2;

		return 3 + ( ( above->refs [ 0 ] == AV1_BACK ) == ( left->refs [ 0 ] == AV1_BACK ) ? 1 : 0 );

	}

	if ( above && left )
		return above_pair ? 1 + ( above_one ? 2 : 0 ) : left_pair ? 1 + ( left_one ? 2 : 0 ) : 2;

	if ( above_pair )
		return above_one ? 4 : 0;

	if ( left_pair )
		return left_one ? 4 : 0;

	return 2;

}

void films::av1_refs_read ( const av1_decoder& of, av1_tile& tile ) {

	av1_block& now = *tile.now;
	av1_chances& chances = tile.chances;

	now.refs [ 1 ] = -1;

	if ( now.skip_pair ) {

		now.refs [ 0 ] = static_cast < int8_t > ( of.head.skip_refs [ 0 ] );
		now.refs [ 1 ] = static_cast < int8_t > ( of.head.skip_refs [ 1 ] );
		return;

	}

	if ( av1_feature ( of, now.segment, AV1_FEATURE_REF ) ) {

		now.refs [ 0 ] = static_cast < int8_t > ( of.kept.values [ now.segment ] [ AV1_FEATURE_REF ] );
		return;

	}

	if ( av1_feature ( of, now.segment, AV1_FEATURE_SKIP ) || av1_feature ( of, now.segment, AV1_FEATURE_GLOBAL ) ) {

		now.refs [ 0 ] = AV1_LAST;
		return;

	}

	if ( !of.head.pairs || tile.wide < 2 || tile.high < 2 || !av1_flag ( tile.bits, chances.paired [ av1_near_paired ( tile ) ] ) ) {

		now.refs [ 0 ] = static_cast < int8_t > ( av1_ref_read ( tile ) );
		return;

	}

	if ( !av1_flag ( tile.bits, chances.pair_way [ av1_near_way ( tile ) ] ) ) {

		av1_refs_read_one_way ( tile );
		return;

	}

	now.refs [ 0 ] = static_cast < int8_t > ( av1_ref_read_first ( tile ) );
	now.refs [ 1 ] = static_cast < int8_t > ( av1_ref_read_back ( tile ) );

}

int32_t films::av1_mode_read ( const av1_decoder& of, av1_tile& tile ) {

	const av1_block& now = *tile.now;
	const av1_stack& stack = tile.stack;
	av1_chances& chances = tile.chances;

	if ( now.skip_pair )
		return AV1_MODE_NEAREST_NEAREST;

	if ( av1_feature ( of, now.segment, AV1_FEATURE_SKIP ) || av1_feature ( of, now.segment, AV1_FEATURE_GLOBAL ) )
		return AV1_MODE_GLOBAL;

	if ( now.refs [ 1 ] > 0 )
		return AV1_MODE_NEAREST_NEAREST + av1_take ( tile.bits, chances.pair_mode [ av1_pair_contexts [ stack.near_context >> 1 ] [ stock::min ( stack.new_context, 4 ) ] ], 8 );

	if ( !av1_flag ( tile.bits, chances.new_move [ stack.new_context ] ) )
		return AV1_MODE_NEW;

	if ( !av1_flag ( tile.bits, chances.still_move [ stack.still_context ] ) )
		return AV1_MODE_GLOBAL;

	return av1_flag ( tile.bits, chances.near_move [ stack.near_context ] ) ? AV1_MODE_NEAR : AV1_MODE_NEAREST;

}

int32_t films::av1_which_read ( av1_tile& tile ) {

	int32_t mode = tile.now->mode;
	bool fresh = mode == AV1_MODE_NEW || mode == AV1_MODE_NEW_NEW;
	bool near = mode == AV1_MODE_NEAR || mode == AV1_MODE_NEAR_NEAR || mode == AV1_MODE_NEAR_NEW || mode == AV1_MODE_NEW_NEAR;
	int32_t at = near ? 1 : 0;

	if ( !fresh && !near )
		return 0;

	for ( int32_t end = at + 2; at < end && tile.stack.count > at + 1; at++ )
		if ( !av1_flag ( tile.bits, tile.chances.further [ tile.stack.further [ at ] ] ) )
			break;

	return at;

}

void films::av1_blend_read ( const av1_decoder& of, av1_tile& tile ) {

	av1_block& now = *tile.now;

	if ( now.skip_pair || !of.sequence.blends || now.refs [ 1 ] > 0 || now.size < AV1_BLOCK_8X8 || now.size > AV1_BLOCK_32X32 )
		return;

	int32_t group = av1_size_group [ now.size ] - 1;

	if ( !av1_flag ( tile.bits, tile.chances.blend [ group ] ) )
		return;

	tile.blend_mode = av1_take ( tile.bits, tile.chances.blend_mode [ group ], 4 );
	tile.blend = av1_blend::INTRA;
	now.refs [ 1 ] = 0;
	tile.tilt [ 0 ] = 0;
	tile.tilt [ 1 ] = 0;

	if ( av1_flag ( tile.bits, tile.chances.blend_wedge [ now.size ] ) ) {

		tile.blend = av1_blend::WEDGE;
		tile.wedge = av1_take ( tile.bits, tile.chances.wedge [ now.size ], 16 );
		tile.wedge_sign = 0;

	}

}

void films::av1_motion_read ( const av1_decoder& of, av1_tile& tile ) {

	const av1_block& now = *tile.now;

	if ( now.skip_pair || !of.head.motions || tile.wide < 2 || tile.high < 2 || now.refs [ 1 ] >= 0 )
		return;

	if ( !of.head.whole_moves && now.mode == AV1_MODE_GLOBAL && of.kept.warps [ now.refs [ 0 ] ].kind > av1_warp_kind::SHIFT )
		return;

	if ( !av1_overlaps ( of, tile ) )
		return;

	av1_samples_find ( of, tile );

	if ( of.head.whole_moves || tile.sample_count == 0 || !of.head.warps || of.scales [ now.refs [ 0 ] ].scaled )
		tile.motion = av1_flag ( tile.bits, tile.chances.overlap [ now.size ] ) ? av1_motion::OVERLAP : av1_motion::PLAIN;
	else
		tile.motion = static_cast < av1_motion > ( av1_take ( tile.bits, tile.chances.motion [ now.size ], 3 ) );

}

void films::av1_pair_kind_read ( const av1_decoder& of, av1_tile& tile ) {

	av1_block& now = *tile.now;
	av1_chances& chances = tile.chances;
	const av1_block* sides [ 2 ] = { tile.above, tile.left };

	now.even = true;

	if ( now.skip_pair || now.refs [ 1 ] <= 0 )
		return;

	if ( of.sequence.masks ) {

		int32_t near = 0;

		for ( const av1_block* from : sides )
			if ( from )
				near += from->refs [ 1 ] > 0 ? ( from->grouped ? 1 : 0 ) : from->refs [ 0 ] == AV1_FAR ? 3 : 0;

		now.grouped = av1_flag ( tile.bits, chances.pair_group [ stock::min ( near, 5 ) ] );

	}

	if ( !now.grouped ) {

		if ( !of.sequence.distances )
			return;

		int32_t first = av1_order_gap ( of, of.head.orders [ now.refs [ 0 ] ], of.head.order );
		int32_t second = av1_order_gap ( of, of.head.orders [ now.refs [ 1 ] ], of.head.order );
		int32_t near = first == second || first == -second ? 3 : 0;

		for ( const av1_block* from : sides )
			if ( from )
				near += from->refs [ 1 ] > 0 ? ( from->even ? 1 : 0 ) : from->refs [ 0 ] == AV1_FAR ? 1 : 0;

		now.even = av1_flag ( tile.bits, chances.pair_even [ near ] );
		tile.blend = now.even ? av1_blend::EVEN : av1_blend::DISTANCE;
		return;

	}

	tile.blend = !av1_wedges ( now.size ) || av1_flag ( tile.bits, chances.pair_kind [ now.size ] ) ? av1_blend::APART : av1_blend::WEDGE;

	if ( tile.blend == av1_blend::WEDGE ) {

		tile.wedge = av1_take ( tile.bits, chances.wedge [ now.size ], 16 );
		tile.wedge_sign = static_cast < int32_t > ( av1_bit ( tile.bits ) );

	} else
		tile.mask_sign = static_cast < int32_t > ( av1_bit ( tile.bits ) );

}

void films::av1_filters_read ( const av1_decoder& of, av1_tile& tile ) {

	av1_block& now = *tile.now;
	bool pair = now.refs [ 1 ] > 0;
	bool needed = !now.skip_pair && tile.motion != av1_motion::WARPED;

	if ( of.head.filter != AV1_FILTER_PICKED ) {

		now.filters [ 0 ] = static_cast < uint8_t > ( of.head.filter );
		now.filters [ 1 ] = now.filters [ 0 ];
		return;

	}

	if ( needed && tile.wide > 1 && tile.high > 1 && ( now.mode == AV1_MODE_GLOBAL || now.mode == AV1_MODE_GLOBAL_GLOBAL ) )
		needed = of.kept.warps [ now.refs [ 0 ] ].kind == av1_warp_kind::SHIFT || ( pair && of.kept.warps [ now.refs [ 1 ] ].kind == av1_warp_kind::SHIFT );

	for ( int32_t way = 0; needed && way < ( of.sequence.two_filters ? 2 : 1 ); way++ ) {

		int32_t near [ 2 ] = { 3, 3 };

		for ( int32_t i = 0; i < 2; i++ ) {

			const av1_block* from = i ? tile.above : tile.left;

			if ( from && ( from->refs [ 0 ] == now.refs [ 0 ] || from->refs [ 1 ] == now.refs [ 0 ] ) )
				near [ i ] = from->filters [ way ];

		}

		int32_t kind = near [ 0 ] == near [ 1 ] || near [ 1 ] == 3 ? near [ 0 ] : near [ 0 ] == 3 ? near [ 1 ] : 3;

		now.filters [ way ] = static_cast < uint8_t > ( av1_take ( tile.bits, tile.chances.filter [ way * 8 + ( pair ? 4 : 0 ) + kind ], 3 ) );

	}

	if ( !of.sequence.two_filters )
		now.filters [ 1 ] = now.filters [ 0 ];

}