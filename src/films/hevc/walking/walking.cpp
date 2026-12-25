#include "films/hevc/walking/walking.h"
#include "films/hevc/asking/asking.h"
#include "films/hevc/beside/beside.h"
#include "films/hevc/offsets/offsets.h"
#include "films/hevc/units/units.h"

int32_t films::hevc_slice_address ( const hevc_decoder& of, int32_t which ) {

	while ( which > 0 && of.slices [ which ]->head.dependent )
		which--;

	return of.slices [ which ]->head.at;

}

int32_t films::hevc_slice_set ( const hevc_head& of ) {

	if ( of.kind == hevc_slice_kind::I )
		return 0;

	return ( of.kind == hevc_slice_kind::P ) != of.chance_flip ? 1 : 2;

}

void films::hevc_walk_reopen ( hevc_walk& in ) {

	in.bits.at = avc_chances_place ( in.chances );
	avc_even ( in.bits );
	in.damaged = in.damaged || in.bits.over || in.bits.at >= in.bits.size * 8;
	avc_chances_open ( in.chances, in.bits );

}

void films::hevc_tree_begin ( hevc_decoder& of, hevc_walk& in, bool first ) {

	const hevc_head& head = in.rules->head;
	int32_t unit = of.now.unit;
	int32_t across = in.at % of.now.across;
	int32_t down = in.at / of.now.across;
	bool tile_first = across == of.tile_left [ in.at ] && down == of.tile_top [ in.at ];
	bool row_first = of.look.rows_apart && across == of.tile_left [ in.at ];

	in.tree_x = across << unit;
	in.tree_y = down << unit;
	in.tree = &of.trees [ in.at ];
	*in.tree = hevc_tree { };
	in.tree->slice = in.slice;
	in.tree->address = in.address;
	in.tree->first = of.tasks.count ( );
	of.pictures [ of.current ].slices [ in.at ] = in.slice;

	if ( tile_first || row_first || ( first && !head.dependent ) )
		in.quant_fresh = true;

	if ( !tile_first && row_first && hevc_beside_open ( of, in.tree_x, in.tree_y, in.tree_x + ( 1 << unit ), in.tree_y - ( 1 << unit ) ) )
		hevc_chances_load ( in, of.saved_row );
	else if ( !tile_first && !row_first && first && head.dependent )
		hevc_chances_load ( in, of.saved_part );
	else if ( tile_first || row_first || first )
		hevc_chances_begin ( in, hevc_slice_set ( head ), head.quant );

}

void films::hevc_tree_end ( hevc_decoder& of, hevc_walk& in ) {

	bool more = in.damaged || in.chances.over;

	in.tree->damaged = more;
	in.ended = true;

	if ( more )
		return;

	if ( of.look.rows_apart && in.at % of.now.across == of.tile_left [ in.at ] + 1 )
		hevc_chances_save ( in, of.saved_row );

	if ( avc_chances_last ( in.chances ) ) {

		if ( of.look.dependent )
			hevc_chances_save ( in, of.saved_part );

		return;

	}

	int32_t place = of.tile_place [ in.at ] + 1;

	if ( place >= of.now.across * of.now.down )
		return;

	int32_t next = of.tile_order [ place ];
	bool apart = of.tiles [ next ] != of.tiles [ in.at ] || ( of.look.rows_apart && next % of.now.across == of.tile_left [ next ] );

	if ( apart ) {

		if ( !avc_chances_last ( in.chances ) )
			return;

		hevc_walk_reopen ( in );

	}

	in.at = next;
	in.ended = in.damaged || of.trees [ next ].slice >= 0;

}

void films::hevc_slice_walk ( hevc_decoder& of, int32_t which, const avc_bits& bits ) {

	const hevc_slice& slice = *of.slices [ which ];
	hevc_walk in;
	bool first = true;

	in.bits = bits;
	in.rules = &slice;
	in.slice = which;
	in.address = hevc_slice_address ( of, which );
	in.at = slice.head.at;
	in.last_quant = slice.head.dependent ? of.last_quant : slice.head.quant;

	if ( of.trees [ in.at ].slice >= 0 )
		return;

	avc_chances_open ( in.chances, in.bits );

	while ( !in.ended ) {

		hevc_tree_begin ( of, in, first );
		hevc_offsets_read ( of, in );
		hevc_tree_walk ( of, in, in.tree_x, in.tree_y, of.now.unit, 0 );
		hevc_tree_end ( of, in );
		first = false;

	}

	of.last_quant = in.last_quant;

}