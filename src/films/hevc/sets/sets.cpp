#include "films/hevc/sets/sets.h"
#include "films/frame/frame.h"
#include "films/hevc/scales/scales.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

int32_t films::hevc_width ( int32_t count ) {

	return count > 1 ? 32 - __builtin_clz ( static_cast < uint32_t > ( count - 1 ) ) : 0;

}

void films::hevc_profile_skip ( avc_bits& from, int32_t subs ) {

	bool profiles [ HEVC_SUBS_MOST ] = { };
	bool levels [ HEVC_SUBS_MOST ] = { };

	avc_skip ( from, 96 );

	for ( int32_t i = 0; i < subs; i++ ) {

		profiles [ i ] = avc_flag ( from );
		levels [ i ] = avc_flag ( from );

	}

	if ( subs > 0 )
		avc_skip ( from, ( 8 - subs ) * 2 );

	for ( int32_t i = 0; i < subs; i++ )
		avc_skip ( from, ( profiles [ i ] ? 88 : 0 ) + ( levels [ i ] ? 8 : 0 ) );

}

bool films::hevc_rules_read ( hevc_decoder& of, avc_bits& from, stock::text& why ) {

	hevc_rules made;

	why = stock::text ( "an H.265 stream has a damaged start" );
	avc_skip ( from, 4 );

	int32_t subs = static_cast < int32_t > ( avc_take ( from, 3 ) );

	if ( subs >= HEVC_SUBS_MOST )
		return false;

	avc_skip ( from, 1 );
	hevc_profile_skip ( from, subs );

	int32_t which = avc_number ( from );

	made.chroma = avc_number ( from );

	if ( from.over || which >= HEVC_RULES_MOST || made.chroma > 3 )
		return false;

	if ( made.chroma == 3 && avc_flag ( from ) ) {

		why = stock::text ( "it is H.265 with its color planes kept apart, which Lathe does not read" );
		return false;

	}

	if ( !hevc_rules_frame ( made, from ) )
		return false;

	int32_t depth = avc_number ( from );
	int32_t chroma_depth = avc_number ( from );

	if ( from.over || depth > 8 || chroma_depth > 8 )
		return false;

	if ( depth + 8 > HEVC_DEPTH_MOST ) {

		why = stock::text ( "it is H.265 with more than 12 bits for each color, which Lathe does not read" );
		return false;

	}

	if ( made.chroma != 0 && depth != chroma_depth ) {

		why = stock::text ( "it is H.265 with more bits for light than for color, which Lathe does not read" );
		return false;

	}

	made.depth = depth + 8;
	made.order_bits = 4 + stock::min ( avc_number ( from ), HEVC_ORDER_BITS_MOST );

	for ( int32_t i = avc_flag ( from ) ? 0 : subs; i <= subs; i++ )
		for ( int32_t k = 0; k < 3; k++ )
			avc_long ( from );

	if ( from.over || made.order_bits > HEVC_ORDER_BITS_MOST || !hevc_rules_units ( made, from ) || !hevc_rules_tools ( made, from ) || !hevc_rules_past ( made, from ) )
		return false;

	if ( avc_flag ( from ) )
		hevc_colors_read ( made, from, subs );

	if ( from.over || !hevc_rules_more ( made, from, why ) )
		return false;

	made.set = true;
	of.rules [ which ] = made;
	why = stock::text ( );

	return true;

}

bool films::hevc_rules_frame ( hevc_rules& to, avc_bits& from ) {

	to.width = avc_number ( from );
	to.height = avc_number ( from );

	if ( from.over || to.width < 8 || to.height < 8 || to.width > FRAME_SIDE_MOST || to.height > FRAME_SIDE_MOST || static_cast < int64_t > ( to.width ) * to.height > FRAME_PIXELS_MOST )
		return false;

	if ( !avc_flag ( from ) )
		return true;

	int32_t wide = to.chroma == 1 || to.chroma == 2 ? 2 : 1;
	int32_t high = to.chroma == 1 ? 2 : 1;
	int64_t left = avc_number ( from ) * static_cast < int64_t > ( wide );
	int64_t right = avc_number ( from ) * static_cast < int64_t > ( wide );
	int64_t top = avc_number ( from ) * static_cast < int64_t > ( high );
	int64_t bottom = avc_number ( from ) * static_cast < int64_t > ( high );

	if ( from.over || left + right >= to.width || top + bottom >= to.height )
		return false;

	to.left = static_cast < int32_t > ( left );
	to.right = static_cast < int32_t > ( right );
	to.top = static_cast < int32_t > ( top );
	to.bottom = static_cast < int32_t > ( bottom );

	return true;

}

bool films::hevc_rules_units ( hevc_rules& to, avc_bits& from ) {

	int32_t least = avc_number ( from );
	int32_t more = avc_number ( from );
	int32_t turn_least = avc_number ( from );
	int32_t turn_more = avc_number ( from );

	to.splits_moved = avc_number ( from );
	to.splits_inside = avc_number ( from );

	if ( from.over || least > 3 || more > 3 || turn_least > 3 || turn_more > 3 || to.splits_moved > 4 || to.splits_inside > 4 )
		return false;

	to.unit_small = least + 3;
	to.unit = to.unit_small + more;
	to.turn_small = turn_least + 2;
	to.turn_big = to.turn_small + turn_more;

	if ( to.unit < 4 || to.unit > 6 || to.turn_small >= to.unit_small || to.turn_big > stock::min ( to.unit, 5 ) )
		return false;

	int32_t side = 1 << to.unit;
	int32_t least_side = 1 << to.unit_small;

	to.across = ( to.width + side - 1 ) >> to.unit;
	to.down = ( to.height + side - 1 ) >> to.unit;

	return to.width % least_side == 0 && to.height % least_side == 0;

}

bool films::hevc_rules_tools ( hevc_rules& to, avc_bits& from ) {

	to.scaled = avc_flag ( from );

	if ( to.scaled ) {

		hevc_scales_usual ( to.scales );

		if ( avc_flag ( from ) && !hevc_scales_read ( to.scales, from ) )
			return false;

	}

	to.uneven = avc_flag ( from );
	to.offsets = avc_flag ( from );
	to.plain = avc_flag ( from );

	if ( !to.plain )
		return !from.over;

	to.plain_depths [ 0 ] = static_cast < int32_t > ( avc_take ( from, 4 ) ) + 1;
	to.plain_depths [ 1 ] = static_cast < int32_t > ( avc_take ( from, 4 ) ) + 1;

	int32_t least = avc_number ( from );
	int32_t more = avc_number ( from );

	to.plain_kept = avc_flag ( from );

	if ( from.over || least > 2 || more > 2 || to.plain_depths [ 0 ] > to.depth || ( to.chroma != 0 && to.plain_depths [ 1 ] > to.depth ) )
		return false;

	to.plain_small = least + 3;
	to.plain_big = to.plain_small + more;

	return to.plain_big <= stock::min ( to.unit, 5 ) && to.plain_small >= stock::min ( to.unit_small, 5 );

}

bool films::hevc_rules_past ( hevc_rules& to, avc_bits& from ) {

	int32_t count = avc_number ( from );

	if ( from.over || count >= HEVC_PAST_SETS )
		return false;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( !hevc_past_read ( to, i, from, to.sets [ i ] ) )
			return false;

		to.set_count = i + 1;

	}

	to.far = avc_flag ( from );

	if ( to.far ) {

		to.far_count = avc_number ( from );

		if ( from.over || to.far_count >= HEVC_FAR_MOST )
			return false;

		for ( int32_t i = 0; i < to.far_count; i++ ) {

			to.far_orders [ i ] = static_cast < int32_t > ( avc_take ( from, to.order_bits ) );
			to.far_used [ i ] = avc_flag ( from );

		}

	}

	to.past_moves = avc_flag ( from );
	to.strong = avc_flag ( from );

	return !from.over;

}

bool films::hevc_past_add ( hevc_past_set& to, int32_t side, int32_t step, bool used ) {

	int32_t& count = to.counts [ side ];

	if ( count >= HEVC_PAST_MOST || stock::abs ( step ) > HEVC_STEP_MOST * HEVC_PAST_MOST )
		return false;

	to.steps [ side ] [ count ] = step;
	to.used [ side ] [ count ] = used;
	count++;

	return true;

}

bool films::hevc_past_guess ( const hevc_past_set& source, avc_bits& from, hevc_past_set& to ) {

	bool negative = avc_flag ( from );
	int32_t size = avc_number ( from );
	int32_t total = source.counts [ 0 ] + source.counts [ 1 ];
	bool used [ HEVC_PAST_MOST * 2 + 1 ] = { };
	bool taken [ HEVC_PAST_MOST * 2 + 1 ] = { };

	if ( from.over || size >= HEVC_STEP_MOST )
		return false;

	int32_t by = negative ? -size - 1 : size + 1;

	for ( int32_t i = 0; i <= total; i++ ) {

		used [ i ] = avc_flag ( from );
		taken [ i ] = used [ i ] || avc_flag ( from );

	}

	for ( int32_t side = 0; side < 2; side++ ) {

		int32_t sign = side == 0 ? -1 : 1;
		int32_t other = 1 - side;
		int32_t mine = side == 0 ? 0 : source.counts [ 0 ];
		int32_t theirs = side == 0 ? source.counts [ 0 ] : 0;

		for ( int32_t i = source.counts [ other ] - 1; i >= 0; i-- ) {

			int32_t step = source.steps [ other ] [ i ] + by;

			if ( step * sign > 0 && taken [ theirs + i ] && !hevc_past_add ( to, side, step, used [ theirs + i ] ) )
				return false;

		}

		if ( by * sign > 0 && taken [ total ] && !hevc_past_add ( to, side, by, used [ total ] ) )
			return false;

		for ( int32_t i = 0; i < source.counts [ side ]; i++ ) {

			int32_t step = source.steps [ side ] [ i ] + by;

			if ( step * sign > 0 && taken [ mine + i ] && !hevc_past_add ( to, side, step, used [ mine + i ] ) )
				return false;

		}

	}

	return !from.over && to.counts [ 0 ] + to.counts [ 1 ] <= HEVC_PAST_MOST;

}

bool films::hevc_past_read ( const hevc_rules& rules, int32_t which, avc_bits& from, hevc_past_set& to ) {

	to = hevc_past_set { };

	if ( which > 0 && avc_flag ( from ) ) {

		int32_t back = which == rules.set_count && !rules.set ? 0 : which == rules.set_count ? avc_number ( from ) : 0;

		if ( from.over || back >= which )
			return false;

		return hevc_past_guess ( rules.sets [ which - 1 - back ], from, to );

	}

	int32_t counts [ 2 ] = { avc_number ( from ), 0 };

	counts [ 1 ] = avc_number ( from );

	if ( from.over || counts [ 0 ] > HEVC_PAST_MOST || counts [ 1 ] > HEVC_PAST_MOST || counts [ 0 ] + counts [ 1 ] > HEVC_PAST_MOST )
		return false;

	for ( int32_t side = 0; side < 2; side++ ) {

		int32_t step = 0;

		for ( int32_t i = 0; i < counts [ side ]; i++ ) {

			int32_t more = avc_number ( from );

			if ( from.over || more >= HEVC_STEP_MOST )
				return false;

			step += side == 0 ? -more - 1 : more + 1;

			if ( !hevc_past_add ( to, side, step, avc_flag ( from ) ) )
				return false;

		}

	}

	return !from.over;

}

void films::hevc_supply_skip ( avc_bits& from, int32_t count, bool parted ) {

	for ( int32_t i = 0; i < count && !from.over; i++ ) {

		for ( int32_t k = 0; k < ( parted ? 4 : 2 ); k++ )
			avc_long ( from );

		avc_skip ( from, 1 );

	}

}

void films::hevc_timing_skip ( avc_bits& from, int32_t subs ) {

	bool given [ 2 ] = { };
	bool parted = false;

	given [ 0 ] = avc_flag ( from );
	given [ 1 ] = avc_flag ( from );

	if ( given [ 0 ] || given [ 1 ] ) {

		parted = avc_flag ( from );
		avc_skip ( from, parted ? 19 : 0 );
		avc_skip ( from, parted ? 12 : 8 );
		avc_skip ( from, 15 );

	}

	for ( int32_t i = 0; i <= subs && !from.over; i++ ) {

		bool steady = avc_flag ( from ) || avc_flag ( from );
		bool low = false;
		int32_t count = 1;

		if ( steady )
			avc_long ( from );
		else
			low = avc_flag ( from );

		if ( !low )
			count = stock::min ( avc_number ( from ), HEVC_SUPPLY_MOST ) + 1;

		for ( bool one : given )
			if ( one )
				hevc_supply_skip ( from, count, parted );

	}

}

void films::hevc_colors_read ( hevc_rules& to, avc_bits& from, int32_t subs ) {

	if ( avc_flag ( from ) && avc_take ( from, 8 ) == HEVC_SHAPE_GIVEN )
		avc_skip ( from, 32 );

	if ( avc_flag ( from ) )
		avc_skip ( from, 1 );

	if ( avc_flag ( from ) ) {

		int32_t matrix = 2;

		avc_skip ( from, 3 );
		to.full = avc_flag ( from );

		if ( avc_flag ( from ) ) {

			avc_skip ( from, 16 );
			matrix = static_cast < int32_t > ( avc_take ( from, 8 ) );

		}

		to.space = matrix == 0 && to.chroma == 3 ? 7 : matrix == 1 ? 2 : matrix == 5 || matrix == 6 ? 1 : matrix == 7 ? 4 : matrix == 9 || matrix == 10 ? 5 : 0;

	}

	if ( avc_flag ( from ) )
		for ( int32_t i = 0; i < 2; i++ )
			avc_long ( from );

	avc_skip ( from, 3 );

	if ( avc_flag ( from ) )
		for ( int32_t i = 0; i < 4; i++ )
			avc_long ( from );

	if ( avc_flag ( from ) ) {

		avc_skip ( from, 64 );

		if ( avc_flag ( from ) )
			avc_long ( from );

		if ( avc_flag ( from ) )
			hevc_timing_skip ( from, subs );

	}

	if ( !avc_flag ( from ) )
		return;

	avc_skip ( from, 3 );

	for ( int32_t i = 0; i < 5; i++ )
		avc_long ( from );

}

bool films::hevc_rules_more ( hevc_rules& to, avc_bits& from, stock::text& why ) {

	if ( !avc_flag ( from ) )
		return !from.over;

	bool more = avc_flag ( from );

	avc_skip ( from, 7 );

	if ( !more )
		return !from.over;

	to.turned = avc_flag ( from );
	to.still_context = avc_flag ( from );
	to.add_silent = avc_flag ( from );
	to.add_told = avc_flag ( from );

	bool wide = avc_flag ( from );

	to.smooth_off = avc_flag ( from );
	to.fine_offsets = avc_flag ( from );
	to.stats = avc_flag ( from );

	bool even = avc_flag ( from );

	if ( from.over )
		return false;

	if ( wide || even ) {

		why = stock::text ( "it is H.265 with extended precision, which Lathe does not read" );
		return false;

	}

	return true;

}

bool films::hevc_looks_tiles ( hevc_looks& to, avc_bits& from ) {

	int32_t columns = avc_number ( from );
	int32_t rows = avc_number ( from );

	if ( from.over || columns >= HEVC_PARTS_MOST || rows >= HEVC_PARTS_MOST )
		return false;

	to.columns = columns + 1;
	to.rows = rows + 1;
	to.even = avc_flag ( from );

	if ( !to.even ) {

		for ( int32_t i = 0; i < columns; i++ )
			to.widths [ i ] = stock::min ( avc_number ( from ), FRAME_SIDE_MOST ) + 1;

		for ( int32_t i = 0; i < rows; i++ )
			to.heights [ i ] = stock::min ( avc_number ( from ), FRAME_SIDE_MOST ) + 1;

	}

	to.across_tiles = avc_flag ( from );

	return !from.over;

}

bool films::hevc_looks_read ( hevc_decoder& of, avc_bits& from, stock::text& why ) {

	hevc_looks made;
	int32_t which = avc_number ( from );

	why = stock::text ( "an H.265 stream has a damaged start" );
	made.rules = avc_number ( from );

	if ( from.over || which >= HEVC_LOOKS_MOST || made.rules >= HEVC_RULES_MOST )
		return false;

	made.dependent = avc_flag ( from );
	made.shown_told = avc_flag ( from );
	made.spare_bits = static_cast < int32_t > ( avc_take ( from, 3 ) );
	made.signs_hidden = avc_flag ( from );
	made.chance_told = avc_flag ( from );

	for ( int32_t& one : made.counts )
		one = stock::min ( avc_number ( from ), HEVC_LIST_MOST ) + 1;

	made.quant = 26 + stock::clamp ( avc_signed ( from ), -100, 100 );
	made.inside_only = avc_flag ( from );
	made.still = avc_flag ( from );
	made.quant_told = avc_flag ( from );
	made.quant_depth = made.quant_told ? avc_number ( from ) : 0;

	for ( int32_t& one : made.offsets ) {

		one = avc_signed ( from );

		if ( one < -HEVC_OFFSET_MOST || one > HEVC_OFFSET_MOST )
			return false;

	}

	made.offsets_told = avc_flag ( from );
	made.weighted = avc_flag ( from );
	made.weighted_both = avc_flag ( from );
	made.exact = avc_flag ( from );
	made.tiled = avc_flag ( from );
	made.rows_apart = avc_flag ( from );

	if ( from.over || made.counts [ 0 ] >= HEVC_LIST_MOST || made.counts [ 1 ] >= HEVC_LIST_MOST || made.quant_depth > 3 )
		return false;

	if ( made.tiled && !hevc_looks_tiles ( made, from ) )
		return false;

	made.across_slices = avc_flag ( from );

	if ( avc_flag ( from ) ) {

		made.smooth_told = avc_flag ( from );
		made.smooth_off = avc_flag ( from );

		if ( !made.smooth_off ) {

			made.smooth_b = stock::clamp ( avc_signed ( from ), -6, 6 ) * 2;
			made.smooth_t = stock::clamp ( avc_signed ( from ), -6, 6 ) * 2;

		}

	}

	made.scaled = avc_flag ( from );

	if ( made.scaled ) {

		hevc_scales_usual ( made.scales );

		if ( !hevc_scales_read ( made.scales, from ) )
			return false;

	}

	made.lists_told = avc_flag ( from );
	made.merge_level = stock::min ( avc_number ( from ), 8 ) + 2;
	made.head_more = avc_flag ( from );

	if ( from.over || made.merge_level > 6 || !hevc_looks_more ( made, from ) )
		return false;

	made.set = true;
	of.looks [ which ] = made;
	why = stock::text ( );

	return true;

}

bool films::hevc_looks_more ( hevc_looks& to, avc_bits& from ) {

	if ( !avc_flag ( from ) )
		return !from.over;

	bool more = avc_flag ( from );

	avc_skip ( from, 7 );

	if ( !more )
		return !from.over;

	if ( to.still )
		to.still_most = stock::min ( avc_number ( from ), 8 ) + 2;

	to.cross = avc_flag ( from );
	to.chroma_told = avc_flag ( from );

	if ( to.chroma_told ) {

		to.chroma_depth = avc_number ( from );

		int32_t count = avc_number ( from );

		if ( from.over || to.chroma_depth > 3 || count >= HEVC_CHROMA_STEPS )
			return false;

		to.chroma_count = count + 1;

		for ( int32_t i = 0; i < to.chroma_count; i++ )
			for ( int32_t k = 0; k < 2; k++ )
				to.chroma_steps [ k ] [ i ] = stock::clamp ( avc_signed ( from ), -HEVC_OFFSET_MOST, HEVC_OFFSET_MOST );

	}

	for ( int32_t& one : to.offset_scales )
		one = avc_number ( from );

	return !from.over && to.still_most <= 5 && to.offset_scales [ 0 ] <= HEVC_DEPTH_MOST - 10 && to.offset_scales [ 1 ] <= HEVC_DEPTH_MOST - 10;

}