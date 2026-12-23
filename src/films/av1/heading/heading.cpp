#include "films/av1/heading/heading.h"
#include "films/av1/sequencing/sequencing.h"
#include "films/av1/tables/first/first.h"
#include "films/av1/tables/levels/levels.h"
#include "films/av1/tables/moves/moves.h"
#include "films/frame/frame.h"
#include "stock/essentials/basics/basics.h"

bool films::av1_head_read ( av1_decoder& of, flat_bits& from, stock::text& why ) {

	const av1_sequence& all = of.sequence;
	av1_head& head = of.head;

	head = av1_head { };

	if ( all.short_head ) {

		head.show = true;
		head.safe = true;

	} else {

		if ( flat_flag ( from ) )
			return av1_head_repeat ( of, from, why );

		head.kind = static_cast < av1_kind > ( flat_take ( from, 2 ) );
		head.show = flat_flag ( from );

		if ( head.show && all.modeled && !all.even_time )
			flat_take ( from, all.show_bits );

		head.showable = head.show ? head.kind != av1_kind::KEY : flat_flag ( from );
		head.safe = head.kind == av1_kind::SWITCH || ( head.kind == av1_kind::KEY && head.show ) || flat_flag ( from );

	}

	head.intra = head.kind == av1_kind::KEY || head.kind == av1_kind::INTRA;

	bool fresh = head.kind == av1_kind::KEY && head.show;

	if ( of.broken && head.kind != av1_kind::KEY ) {

		why = stock::text ( "an AV1 frame builds on a damaged frame" );
		return false;

	}

	if ( fresh )
		for ( int32_t& one : of.slots )
			one = -1;

	head.still_chances = flat_flag ( from );
	head.screen = all.screen == AV1_PICKED ? flat_flag ( from ) : all.screen != 0;

	if ( head.screen )
		head.whole_moves = all.whole_moves == AV1_PICKED ? flat_flag ( from ) : all.whole_moves != 0;

	if ( head.intra )
		head.whole_moves = true;

	if ( all.numbered )
		flat_number ( from, all.number_bits );

	head.own_size = head.kind == av1_kind::SWITCH || ( !all.short_head && flat_flag ( from ) );
	head.order = flat_number ( from, all.order_bits );

	if ( !head.intra && !head.safe )
		head.first = flat_number ( from, 3 );

	if ( all.modeled && flat_flag ( from ) )
		for ( int32_t i = 0; i < all.layer_count; i++ ) {

			uint32_t covers = all.layers [ i ].covers;

			if ( all.layers [ i ].timed && ( covers == 0 || ( ( covers >> of.temporal ) & ( covers >> ( of.spatial + 8 ) ) & 1u ) ) )
				flat_take ( from, all.removal_bits );

		}

	head.refresh = head.kind == av1_kind::SWITCH || fresh ? 255u : flat_take ( from, 8 );

	if ( ( !head.intra || head.refresh != 255u ) && head.safe && all.order_bits > 0 )
		for ( int32_t i = 0; i < AV1_SLOTS; i++ ) {

			int32_t order = flat_number ( from, all.order_bits );

			if ( of.slots [ i ] >= 0 && of.frames [ of.slots [ i ] ].order != order )
				of.slots [ i ] = -1;

		}

	if ( head.intra ) {

		av1_head_size ( of, from );
		av1_head_shown_size ( from );
		head.copies = head.screen && head.wide == head.width && flat_flag ( from );

	} else if ( !av1_head_refs ( of, from, why ) )
		return false;

	if ( head.wide > AV1_SIDE_MOST || head.height > AV1_SIDE_MOST ) {

		why = stock::text ( "an AV1 film may be 16384 pixels wide and high at most" );
		return false;

	}

	if ( static_cast < int64_t > ( head.wide ) * head.height > FRAME_PIXELS_MOST ) {

		why = stock::text ( "an AV1 film has more pixels than Lathe shows" );
		return false;

	}

	head.cols = 2 * ( ( head.width + 7 ) >> 3 );
	head.rows = 2 * ( ( head.height + 7 ) >> 3 );
	head.keep_chances = !all.short_head && !head.still_chances && !flat_flag ( from );
	of.segments_before = nullptr;

	if ( head.first == AV1_NO_SLOT ) {

		of.kept = av1_kept { };
		of.chances = av1_first_chances;

		for ( av1_move_chances& one : of.chances.moves ) {

			const uint16_t joint [ 5 ] = { 4096, 11264, 19328, 32768, 0 };

			for ( int32_t i = 0; i < 5; i++ )
				one.joint [ i ] = joint [ i ];

			one.parts [ 0 ] = av1_first_parts;
			one.parts [ 1 ] = av1_first_parts;

		}

	} else {

		const av1_frame& like = of.frames [ of.slots [ head.refs [ head.first ] ] ];

		of.kept = like.kept;
		of.chances = like.chances;

		if ( like.cols == head.cols && like.rows == head.rows )
			of.segments_before = like.segments.data ( );

	}

	for ( int32_t i = 0; i < AV1_REFS_ALL; i++ ) {

		of.warps_before [ i ] = of.kept.warps [ i ];
		of.kept.warps [ i ] = av1_warp { };

	}

	if ( !av1_head_tiles ( of, from, why ) )
		return false;

	av1_head_quant ( of, from );
	av1_head_segments ( of, from );
	av1_head_steps ( of, from );

	if ( head.first == AV1_NO_SLOT )
		of.chances.levels = av1_first_levels [ head.quant <= 20 ? 0 : head.quant <= 60 ? 1 : head.quant <= 120 ? 2 : 3 ];

	if ( !head.segments )
		of.segments_before = nullptr;

	bool even = true;

	for ( int32_t i = 0; i < 3; i++ )
		even = even && head.quant_dc [ i ] == 0 && head.quant_ac [ i ] == 0;

	head.all_lossless = true;

	for ( int32_t i = 0; i < AV1_SEGMENTS; i++ ) {

		head.lossless [ i ] = even && av1_segment_quant ( of, i, head.quant ) == 0;
		head.all_lossless = head.all_lossless && head.lossless [ i ];

	}

	if ( head.all_lossless && head.quant_steps ) {

		why = stock::text ( "an AV1 frame without loss changes its quality" );
		return false;

	}

	av1_head_smooth ( of, from );
	av1_head_dering ( of, from );
	av1_head_mend ( of, from );
	head.sizes_picked = !head.all_lossless && flat_flag ( from );
	head.pairs = !head.intra && flat_flag ( from );
	av1_head_skip_pairs ( of, from );
	head.warps = !head.intra && !head.safe && all.warps && flat_flag ( from );
	head.few_types = flat_flag ( from );
	av1_head_warps ( of, from );

	if ( !av1_head_grain ( of, from, why ) )
		return false;

	if ( from.over ) {

		why = stock::text ( "an AV1 frame ends inside its head" );
		return false;

	}

	return true;

}

bool films::av1_head_repeat ( av1_decoder& of, flat_bits& from, stock::text& why ) {

	const av1_sequence& all = of.sequence;
	av1_head& head = of.head;

	head.repeat = true;
	head.repeated = flat_number ( from, 3 );

	if ( all.modeled && !all.even_time )
		flat_take ( from, all.show_bits );

	if ( all.numbered )
		flat_take ( from, all.number_bits );

	if ( from.over || of.slots [ head.repeated ] < 0 ) {

		why = stock::text ( "an AV1 frame shows a frame that is missing" );
		return false;

	}

	const av1_frame& like = of.frames [ of.slots [ head.repeated ] ];

	head.kind = like.kind;
	head.grain = like.grain;
	head.refresh = head.kind == av1_kind::KEY ? 255u : 0u;

	return true;

}

bool films::av1_head_refs ( av1_decoder& of, flat_bits& from, stock::text& why ) {

	const av1_sequence& all = of.sequence;
	av1_head& head = of.head;
	bool guessed = all.order_bits > 0 && flat_flag ( from );

	if ( guessed ) {

		int32_t last = flat_number ( from, 3 );
		int32_t golden = flat_number ( from, 3 );

		if ( of.slots [ last ] < 0 || of.slots [ golden ] < 0 ) {

			why = stock::text ( "an AV1 frame builds on a frame that is missing" );
			return false;

		}

		av1_head_refs_guess ( of, last, golden );

	}

	for ( int32_t& one : head.refs ) {

		if ( !guessed )
			one = flat_number ( from, 3 );

		if ( all.numbered )
			flat_take ( from, all.number_step_bits );

		if ( of.slots [ one ] < 0 ) {

			why = stock::text ( "an AV1 frame builds on a frame that is missing" );
			return false;

		}

	}

	bool found = false;

	for ( int32_t i = 0; head.own_size && !head.safe && i < AV1_REFS && !found; i++ ) {

		found = flat_flag ( from );

		if ( found ) {

			const av1_frame& like = of.frames [ of.slots [ head.refs [ i ] ] ];

			head.wide = like.picture.width;
			head.height = like.picture.height;
			av1_head_shrink ( of, from );

		}

	}

	if ( !found ) {

		av1_head_size ( of, from );
		av1_head_shown_size ( from );

	}

	for ( int32_t one : head.refs ) {

		const raw_picture& like = of.frames [ of.slots [ one ] ].picture;

		if ( 2 * head.width < like.width || 2 * head.height < like.height || head.width > 16 * like.width || head.height > 16 * like.height ) {

			why = stock::text ( "an AV1 frame builds on a frame of a very different size" );
			return false;

		}

		if ( like.depth != all.depth || like.across != all.across || like.down != all.down ) {

			why = stock::text ( "an AV1 frame builds on a frame with other colors" );
			return false;

		}

	}

	head.fine_moves = !head.whole_moves && flat_flag ( from );
	head.filter = flat_flag ( from ) ? AV1_FILTER_PICKED : flat_number ( from, 2 );
	head.motions = flat_flag ( from );
	head.field = !head.safe && all.fields && flat_flag ( from );

	for ( int32_t i = 0; i < AV1_REFS; i++ ) {

		int32_t order = of.frames [ of.slots [ head.refs [ i ] ] ].order;

		head.orders [ i + 1 ] = order;
		head.behind [ i + 1 ] = av1_order_gap ( of, order, head.order ) > 0;

	}

	return true;

}

void films::av1_head_refs_guess ( av1_decoder& of, int32_t last, int32_t golden ) {

	const uint8_t rest [ 5 ] = { AV1_LAST2, AV1_LAST3, AV1_BACK, AV1_BACK2, AV1_FAR };
	av1_head& head = of.head;
	int32_t middle = 1 << ( of.sequence.order_bits - 1 );
	int32_t orders [ AV1_SLOTS ] = { };
	bool used [ AV1_SLOTS ] = { };
	int32_t oldest = 0;

	for ( int32_t i = 0; i < AV1_SLOTS; i++ ) {

		int32_t order = of.slots [ i ] < 0 ? 0 : of.frames [ of.slots [ i ] ].order;

		orders [ i ] = middle + av1_order_gap ( of, order, head.order );

		if ( orders [ i ] < orders [ oldest ] )
			oldest = i;

	}

	for ( int32_t& one : head.refs )
		one = -1;

	head.refs [ AV1_LAST - 1 ] = last;
	head.refs [ AV1_GOLDEN - 1 ] = golden;
	used [ last ] = true;
	used [ golden ] = true;
	head.refs [ AV1_FAR - 1 ] = av1_head_ref_find ( orders, used, middle, true, true );
	head.refs [ AV1_BACK - 1 ] = av1_head_ref_find ( orders, used, middle, true, false );
	head.refs [ AV1_BACK2 - 1 ] = av1_head_ref_find ( orders, used, middle, true, false );

	for ( uint8_t one : rest )
		if ( head.refs [ one - 1 ] < 0 )
			head.refs [ one - 1 ] = av1_head_ref_find ( orders, used, middle, false, true );

	for ( int32_t& one : head.refs )
		if ( one < 0 )
			one = oldest;

}

int32_t films::av1_head_ref_find ( const int32_t* orders, bool* used, int32_t middle, bool after, bool latest ) {

	int32_t found = -1;

	for ( int32_t i = 0; i < AV1_SLOTS; i++ ) {

		if ( used [ i ] || ( orders [ i ] >= middle ) != after )
			continue;

		if ( found < 0 || ( latest ? orders [ i ] >= orders [ found ] : orders [ i ] < orders [ found ] ) )
			found = i;

	}

	if ( found >= 0 )
		used [ found ] = true;

	return found;

}

void films::av1_head_size ( av1_decoder& of, flat_bits& from ) {

	const av1_sequence& all = of.sequence;

	of.head.wide = of.head.own_size ? flat_number ( from, all.width_bits ) + 1 : all.width;
	of.head.height = of.head.own_size ? flat_number ( from, all.height_bits ) + 1 : all.height;
	av1_head_shrink ( of, from );

}

void films::av1_head_shrink ( av1_decoder& of, flat_bits& from ) {

	av1_head& head = of.head;

	head.shrink = of.sequence.grows && flat_flag ( from ) ? flat_number ( from, 3 ) + AV1_SHRINK_LEAST : 8;
	head.width = ( head.wide * 8 + head.shrink / 2 ) / head.shrink;

}

void films::av1_head_shown_size ( flat_bits& from ) {

	if ( flat_flag ( from ) )
		flat_take ( from, 32 );

}

int32_t films::av1_log_to ( int32_t from, int32_t to ) {

	int32_t log = 0;

	while ( ( from << log ) < to )
		log++;

	return log;

}

bool films::av1_head_tiles ( av1_decoder& of, flat_bits& from, stock::text& why ) {

	av1_head& head = of.head;
	int32_t shift = of.sequence.large ? 5 : 4;
	int32_t across = ( head.cols + ( 1 << shift ) - 1 ) >> shift;
	int32_t down = ( head.rows + ( 1 << shift ) - 1 ) >> shift;
	int32_t wide_most = AV1_TILE_WIDE >> ( shift + 2 );
	int32_t area_most = AV1_TILE_AREA >> ( 2 * ( shift + 2 ) );
	int32_t col_least = av1_log_to ( wide_most, across );
	int32_t col_most = av1_log_to ( 1, stock::min ( across, AV1_TILES_ACROSS ) );
	int32_t row_most = av1_log_to ( 1, stock::min ( down, AV1_TILES_DOWN ) );
	int32_t least = stock::max ( col_least, av1_log_to ( area_most, across * down ) );
	int32_t cols = 0;
	int32_t rows = 0;

	if ( flat_flag ( from ) ) {

		head.tile_col_log = col_least;

		while ( head.tile_col_log < col_most && flat_flag ( from ) )
			head.tile_col_log++;

		int32_t wide = ( across + ( 1 << head.tile_col_log ) - 1 ) >> head.tile_col_log;

		for ( int32_t at = 0; at < across; at += wide )
			head.col_starts [ cols++ ] = at << shift;

		head.tile_row_log = stock::max ( least - head.tile_col_log, 0 );

		while ( head.tile_row_log < row_most && flat_flag ( from ) )
			head.tile_row_log++;

		int32_t high = ( down + ( 1 << head.tile_row_log ) - 1 ) >> head.tile_row_log;

		for ( int32_t at = 0; at < down && rows < AV1_TILES_DOWN; at += high )
			head.row_starts [ rows++ ] = at << shift;

	} else {

		int32_t widest = 1;
		int32_t at = 0;

		while ( at < across && cols < AV1_TILES_ACROSS ) {

			head.col_starts [ cols++ ] = at << shift;

			int32_t wide = flat_below ( from, stock::min ( across - at, wide_most ) ) + 1;

			widest = stock::max ( widest, wide );
			at += wide;

		}

		bool fits = at >= across;
		int32_t area = least > 0 ? ( across * down ) >> ( least + 1 ) : across * down;
		int32_t high_most = stock::max ( area / widest, 1 );

		at = 0;

		while ( at < down && rows < AV1_TILES_DOWN ) {

			head.row_starts [ rows++ ] = at << shift;
			at += flat_below ( from, stock::min ( down - at, high_most ) ) + 1;

		}

		if ( !fits || at < down ) {

			why = stock::text ( "an AV1 frame is cut into too many tiles" );
			return false;

		}

		head.tile_col_log = av1_log_to ( 1, cols );
		head.tile_row_log = av1_log_to ( 1, rows );

	}

	head.col_starts [ cols ] = head.cols;
	head.row_starts [ rows ] = head.rows;
	head.tile_cols = cols;
	head.tile_rows = rows;

	if ( head.tile_col_log > 0 || head.tile_row_log > 0 ) {

		head.tile_kept = flat_number ( from, head.tile_row_log + head.tile_col_log );
		head.tile_size_bytes = flat_number ( from, 2 ) + 1;

	}

	if ( head.tile_kept >= cols * rows ) {

		why = stock::text ( "an AV1 frame names a tile that it does not have" );
		return false;

	}

	return true;

}

int32_t films::av1_head_quant_step ( flat_bits& from ) {

	return flat_flag ( from ) ? flat_folded ( from, 7 ) : 0;

}

void films::av1_head_quant ( av1_decoder& of, flat_bits& from ) {

	const av1_sequence& all = of.sequence;
	av1_head& head = of.head;

	head.quant = flat_number ( from, 8 );
	head.quant_dc [ 0 ] = av1_head_quant_step ( from );

	if ( !all.gray ) {

		bool apart = all.apart_quants && flat_flag ( from );

		head.quant_dc [ 1 ] = av1_head_quant_step ( from );
		head.quant_ac [ 1 ] = av1_head_quant_step ( from );
		head.quant_dc [ 2 ] = apart ? av1_head_quant_step ( from ) : head.quant_dc [ 1 ];
		head.quant_ac [ 2 ] = apart ? av1_head_quant_step ( from ) : head.quant_ac [ 1 ];

	}

	head.matrices = flat_flag ( from );

	if ( !head.matrices )
		return;

	head.matrix [ 0 ] = flat_number ( from, 4 );
	head.matrix [ 1 ] = flat_number ( from, 4 );
	head.matrix [ 2 ] = all.apart_quants ? flat_number ( from, 4 ) : head.matrix [ 1 ];

}

void films::av1_head_segments ( av1_decoder& of, flat_bits& from ) {

	const uint8_t widths [ AV1_FEATURES ] = { 8, 6, 6, 6, 6, 3, 0, 0 };
	const uint8_t most [ AV1_FEATURES ] = { 255, 63, 63, 63, 63, 7, 0, 0 };
	av1_head& head = of.head;
	av1_kept& kept = of.kept;
	bool changed = true;

	head.segments = flat_flag ( from );

	if ( head.segments ) {

		head.segment_map = true;

		if ( head.first != AV1_NO_SLOT ) {

			head.segment_map = flat_flag ( from );
			head.segment_guess = head.segment_map && flat_flag ( from );
			changed = flat_flag ( from );

		}

	}

	for ( int32_t i = 0; changed && i < AV1_SEGMENTS; i++ )
		for ( int32_t k = 0; k < AV1_FEATURES; k++ ) {

			int32_t value = 0;
			bool on = head.segments && flat_flag ( from );

			if ( on && k < AV1_FEATURE_REF )
				value = stock::clamp < int32_t > ( flat_folded ( from, widths [ k ] + 1 ), -most [ k ], most [ k ] );
			else if ( on )
				value = flat_number ( from, widths [ k ] );

			kept.features [ i ] [ k ] = on;
			kept.values [ i ] [ k ] = static_cast < int16_t > ( value );

		}

	for ( int32_t i = 0; i < AV1_SEGMENTS; i++ )
		for ( int32_t k = 0; k < AV1_FEATURES; k++ )
			if ( kept.features [ i ] [ k ] ) {

				head.segment_last = i;
				head.segment_first = head.segment_first || k >= AV1_FEATURE_REF;

			}

}

void films::av1_head_steps ( av1_decoder& of, flat_bits& from ) {

	av1_head& head = of.head;

	head.quant_steps = head.quant > 0 && flat_flag ( from );

	if ( !head.quant_steps )
		return;

	head.quant_step_shift = flat_number ( from, 2 );
	head.smooth_steps = !head.copies && flat_flag ( from );

	if ( head.smooth_steps ) {

		head.smooth_step_shift = flat_number ( from, 2 );
		head.smooth_apart = flat_flag ( from );

	}

}

void films::av1_head_smooth ( av1_decoder& of, flat_bits& from ) {

	av1_head& head = of.head;
	av1_kept& kept = of.kept;

	if ( head.all_lossless || head.copies ) {

		const av1_kept fresh;

		for ( int32_t i = 0; i < AV1_REFS_ALL; i++ )
			kept.ref_shifts [ i ] = fresh.ref_shifts [ i ];

		kept.mode_shifts [ 0 ] = 0;
		kept.mode_shifts [ 1 ] = 0;
		return;

	}

	head.smooth [ 0 ] = flat_number ( from, 6 );
	head.smooth [ 1 ] = flat_number ( from, 6 );

	if ( !of.sequence.gray && ( head.smooth [ 0 ] || head.smooth [ 1 ] ) ) {

		head.smooth [ 2 ] = flat_number ( from, 6 );
		head.smooth [ 3 ] = flat_number ( from, 6 );

	}

	head.sharp = flat_number ( from, 3 );
	head.shifted = flat_flag ( from );

	if ( !head.shifted || !flat_flag ( from ) )
		return;

	for ( int8_t& one : kept.ref_shifts )
		if ( flat_flag ( from ) )
			one = static_cast < int8_t > ( flat_folded ( from, 7 ) );

	for ( int8_t& one : kept.mode_shifts )
		if ( flat_flag ( from ) )
			one = static_cast < int8_t > ( flat_folded ( from, 7 ) );

}

void films::av1_head_dering ( av1_decoder& of, flat_bits& from ) {

	av1_head& head = of.head;

	head.dering = !head.all_lossless && !head.copies && of.sequence.derings;

	if ( !head.dering )
		return;

	head.dering_damp = flat_number ( from, 2 ) + 3;
	head.dering_bits = flat_number ( from, 2 );

	for ( int32_t i = 0; i < 1 << head.dering_bits; i++ ) {

		for ( int32_t k = 0; k < ( of.sequence.gray ? 1 : 2 ); k++ ) {

			int32_t ( &to ) [ 2 ] = k ? head.dering_color [ i ] : head.dering_luma [ i ];

			to [ 0 ] = flat_number ( from, 4 );
			to [ 1 ] = flat_number ( from, 2 );
			to [ 1 ] += to [ 1 ] == 3 ? 1 : 0;

		}

	}

}

void films::av1_head_mend ( av1_decoder& of, flat_bits& from ) {

	const av1_mend_kind kinds [ 4 ] = { av1_mend_kind::NONE, av1_mend_kind::PICKED, av1_mend_kind::WIENER, av1_mend_kind::BOXES };
	const av1_sequence& all = of.sequence;
	av1_head& head = of.head;
	bool colors = false;

	if ( ( head.all_lossless && head.width == head.wide ) || head.copies || !all.mends )
		return;

	for ( int32_t i = 0; i < ( all.gray ? 1 : 3 ); i++ ) {

		head.mend [ i ] = kinds [ flat_take ( from, 2 ) ];
		head.mends = head.mends || head.mend [ i ] != av1_mend_kind::NONE;
		colors = colors || ( i > 0 && head.mend [ i ] != av1_mend_kind::NONE );

	}

	if ( !head.mends )
		return;

	int32_t shift = flat_number ( from, 1 );

	if ( all.large )
		shift++;
	else if ( shift )
		shift += flat_number ( from, 1 );

	head.mend_shift [ 0 ] = 6 + shift;
	head.mend_shift [ 1 ] = head.mend_shift [ 0 ];

	if ( all.across && all.down && colors )
		head.mend_shift [ 1 ] -= flat_number ( from, 1 );

	head.mend_shift [ 2 ] = head.mend_shift [ 1 ];

}

void films::av1_head_skip_pairs ( av1_decoder& of, flat_bits& from ) {

	av1_head& head = of.head;
	int32_t before = 0;
	int32_t after = 0;
	int32_t second = 0;

	if ( head.intra || !head.pairs || of.sequence.order_bits == 0 )
		return;

	for ( int32_t i = 1; i < AV1_REFS_ALL; i++ ) {

		int32_t gap = av1_order_gap ( of, head.orders [ i ], head.order );

		if ( gap < 0 && ( !before || av1_order_gap ( of, head.orders [ i ], head.orders [ before ] ) > 0 ) )
			before = i;

		if ( gap > 0 && ( !after || av1_order_gap ( of, head.orders [ i ], head.orders [ after ] ) < 0 ) )
			after = i;

	}

	for ( int32_t i = 1; before && !after && i < AV1_REFS_ALL; i++ )
		if ( av1_order_gap ( of, head.orders [ i ], head.orders [ before ] ) < 0 && ( !second || av1_order_gap ( of, head.orders [ i ], head.orders [ second ] ) > 0 ) )
			second = i;

	int32_t other = after ? after : second;

	if ( !before || !other )
		return;

	head.skip_refs [ 0 ] = stock::min ( before, other );
	head.skip_refs [ 1 ] = stock::max ( before, other );
	head.skip_pairs = flat_flag ( from );

}

void films::av1_head_warps ( av1_decoder& of, flat_bits& from ) {

	if ( of.head.intra )
		return;

	for ( int32_t ref = 1; ref < AV1_REFS_ALL; ref++ ) {

		av1_warp& to = of.kept.warps [ ref ];

		if ( !flat_flag ( from ) )
			continue;

		to.kind = av1_warp_kind::TURN;

		if ( !flat_flag ( from ) )
			to.kind = flat_flag ( from ) ? av1_warp_kind::SHIFT : av1_warp_kind::FREE;

		if ( to.kind != av1_warp_kind::SHIFT ) {

			to.terms [ 2 ] = av1_head_warp_term ( of, from, to.kind, ref, 2 );
			to.terms [ 3 ] = av1_head_warp_term ( of, from, to.kind, ref, 3 );
			to.terms [ 4 ] = to.kind == av1_warp_kind::FREE ? av1_head_warp_term ( of, from, to.kind, ref, 4 ) : -to.terms [ 3 ];
			to.terms [ 5 ] = to.kind == av1_warp_kind::FREE ? av1_head_warp_term ( of, from, to.kind, ref, 5 ) : to.terms [ 2 ];

		}

		to.terms [ 0 ] = av1_head_warp_term ( of, from, to.kind, ref, 0 );
		to.terms [ 1 ] = av1_head_warp_term ( of, from, to.kind, ref, 1 );

	}

}

int32_t films::av1_head_warp_term ( const av1_decoder& of, flat_bits& from, av1_warp_kind kind, int32_t ref, int32_t which ) {

	int32_t width = AV1_WARP_TERM_BITS;
	int32_t places = AV1_WARP_TERM_PLACES;

	if ( which < 2 && kind == av1_warp_kind::SHIFT ) {

		width = AV1_WARP_ONLY_BITS - ( of.head.fine_moves ? 0 : 1 );
		places = AV1_WARP_ONLY_PLACES - ( of.head.fine_moves ? 0 : 1 );

	} else if ( which < 2 ) {

		width = AV1_WARP_SHIFT_BITS;
		places = AV1_WARP_SHIFT_PLACES;

	}

	int32_t shift = AV1_WARP_PLACES - places;
	int32_t one = which == 2 || which == 5 ? AV1_WARP_ONE : 0;
	int32_t near = ( of.warps_before [ ref ].terms [ which ] >> shift ) - ( one >> shift );

	return av1_head_near ( from, -( 1 << width ), ( 1 << width ) + 1, near ) * ( 1 << shift ) + one;

}

int32_t films::av1_head_near ( flat_bits& from, int32_t low, int32_t high, int32_t near ) {

	int32_t most = high - low;
	int32_t place = near - low;
	int32_t base = 0;
	int32_t value = 0;

	for ( int32_t i = 0; ; i++ ) {

		int32_t width = i ? 2 + i : 3;

		if ( most <= base + ( 3 << width ) ) {

			value = flat_below ( from, most - base ) + base;
			break;

		}

		if ( !flat_flag ( from ) ) {

			value = flat_number ( from, width ) + base;
			break;

		}

		base += 1 << width;

	}

	return low + ( place * 2 <= most ? av1_unfold ( place, value ) : most - 1 - av1_unfold ( most - 1 - place, value ) );

}

bool films::av1_head_grain ( av1_decoder& of, flat_bits& from, stock::text& why ) {

	const av1_sequence& all = of.sequence;
	av1_head& head = of.head;
	av1_grain& grain = head.grain;

	if ( !all.grainy || ( !head.show && !head.showable ) || !flat_flag ( from ) )
		return true;

	int32_t seed = flat_number ( from, 16 );

	if ( head.kind == av1_kind::INTER && !flat_flag ( from ) ) {

		int32_t slot = flat_number ( from, 3 );

		if ( of.slots [ slot ] < 0 ) {

			why = stock::text ( "an AV1 frame takes its grain from a frame that is missing" );
			return false;

		}

		grain = of.frames [ of.slots [ slot ] ].grain;
		grain.seed = seed;
		return true;

	}

	grain.on = true;
	grain.seed = seed;
	grain.luma_count = flat_number ( from, 4 );

	if ( grain.luma_count > AV1_POINTS_LUMA ) {

		why = stock::text ( "an AV1 frame describes too much grain" );
		return false;

	}

	for ( int32_t i = 0; i < grain.luma_count * 2; i++ )
		grain.luma [ i >> 1 ] [ i & 1 ] = static_cast < uint8_t > ( flat_take ( from, 8 ) );

	grain.from_luma = !all.gray && flat_flag ( from );

	if ( !all.gray && !grain.from_luma && !( all.across && all.down && grain.luma_count == 0 ) )
		for ( int32_t k = 0; k < 2; k++ ) {

			grain.color_count [ k ] = flat_number ( from, 4 );

			if ( grain.color_count [ k ] > AV1_POINTS_COLOR ) {

				why = stock::text ( "an AV1 frame describes too much grain" );
				return false;

			}

			for ( int32_t i = 0; i < grain.color_count [ k ] * 2; i++ )
				grain.color [ k ] [ i >> 1 ] [ i & 1 ] = static_cast < uint8_t > ( flat_take ( from, 8 ) );

		}

	grain.scale = flat_number ( from, 2 ) + 8;
	grain.reach = flat_number ( from, 2 );

	int32_t count = 2 * grain.reach * ( grain.reach + 1 );

	for ( int32_t i = 0; grain.luma_count && i < count; i++ )
		grain.luma_mix [ i ] = static_cast < int8_t > ( flat_number ( from, 8 ) - 128 );

	for ( int32_t k = 0; k < 2; k++ )
		for ( int32_t i = 0; ( grain.from_luma || grain.color_count [ k ] ) && i < count + ( grain.luma_count ? 1 : 0 ); i++ )
			grain.color_mix [ k ] [ i ] = static_cast < int8_t > ( flat_number ( from, 8 ) - 128 );

	grain.mix_shift = flat_number ( from, 2 ) + 6;
	grain.noise_shift = flat_number ( from, 2 );

	for ( int32_t k = 0; k < 2; k++ )
		if ( grain.color_count [ k ] ) {

			grain.color_scale [ k ] = flat_number ( from, 8 );
			grain.luma_scale [ k ] = flat_number ( from, 8 );
			grain.offset [ k ] = flat_number ( from, 9 );

		}

	grain.overlap = flat_flag ( from );
	grain.narrow = flat_flag ( from );

	return true;

}

int32_t films::av1_segment_quant ( const av1_decoder& of, int32_t segment, int32_t base ) {

	if ( av1_feature ( of, segment, AV1_FEATURE_QUANT ) )
		base += of.kept.values [ segment ] [ AV1_FEATURE_QUANT ];

	return stock::clamp ( base, 0, 255 );

}