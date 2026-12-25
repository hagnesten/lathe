#include "films/avc/sets/sets.h"
#include "films/avc/tables/codes/codes.h"
#include "films/frame/frame.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

bool films::avc_rules_full ( int32_t profile ) {

	const int32_t full [ ] = { 100, 110, 122, 244, 44, 83, 86, 118, 128, 138, 139, 134, 135 };

	for ( int32_t one : full )
		if ( one == profile )
			return true;

	return false;

}

bool films::avc_rules_read ( avc_decoder& of, avc_bits& from, stock::text& why ) {

	avc_rules made;

	made.profile = static_cast < int32_t > ( avc_take ( from, 8 ) );
	avc_skip ( from, 16 );

	int32_t which = avc_number ( from );

	if ( from.over || which >= AVC_RULES_MOST ) {

		why = stock::text ( "an H.264 stream has a damaged start" );
		return false;

	}

	if ( avc_rules_full ( made.profile ) ) {

		made.chroma = avc_number ( from );

		if ( made.chroma > 3 || ( made.chroma == 3 && avc_flag ( from ) ) ) {

			why = stock::text ( "it is H.264 with its color planes kept apart, which Lathe does not read" );
			return false;

		}

		made.depth = 8 + stock::min ( avc_number ( from ), 8 );
		made.chroma_depth = 8 + stock::min ( avc_number ( from ), 8 );
		made.exact = avc_flag ( from );
		made.listing.set = avc_flag ( from );

		if ( made.listing.set )
			avc_listing_read ( made.listing, from, made.chroma == 3 ? 12 : 8 );

	}

	if ( made.depth > AVC_DEPTH_MOST || made.chroma_depth > AVC_DEPTH_MOST || !avc_rules_frame ( made, from ) ) {

		why = stock::text ( "an H.264 stream has a damaged start" );
		return false;

	}

	if ( made.chroma != 0 && made.depth != made.chroma_depth ) {

		why = stock::text ( "it is H.264 with more bits for light than for color, which Lathe does not read" );
		return false;

	}

	made.set = true;
	of.rules [ which ] = made;

	return true;

}

bool films::avc_rules_frame ( avc_rules& to, avc_bits& from ) {

	to.number_bits = 4 + stock::min ( avc_number ( from ), AVC_NUMBER_BITS_MOST );
	to.order_kind = avc_number ( from );

	if ( to.order_kind == 0 )
		to.order_bits = 4 + stock::min ( avc_number ( from ), AVC_NUMBER_BITS_MOST );

	if ( to.order_kind == 1 ) {

		to.order_still = avc_flag ( from );
		to.order_unkept = avc_signed ( from );
		to.order_between = avc_signed ( from );
		to.order_count = avc_number ( from );

		if ( to.order_count > AVC_CYCLE_MOST )
			return false;

		for ( int32_t i = 0; i < to.order_count; i++ )
			to.orders [ i ] = avc_signed ( from );

	}

	to.kept = avc_number ( from );
	to.gaps = avc_flag ( from );

	int64_t across = avc_number ( from ) + 1ll;
	int64_t rows = avc_number ( from ) + 1ll;

	to.frames_only = avc_flag ( from );
	to.mixed = !to.frames_only && avc_flag ( from );
	to.coarse = avc_flag ( from );

	int64_t down = to.frames_only ? rows : rows * 2;

	if ( from.over || to.number_bits > AVC_NUMBER_BITS_MOST || to.order_bits > AVC_NUMBER_BITS_MOST || to.order_kind > 2 || to.kept > AVC_KEPT_MOST || across > FRAME_SIDE_MOST / 16 || down > FRAME_SIDE_MOST / 16 || across * down * 256 > FRAME_PIXELS_MOST )
		return false;

	to.across = static_cast < int32_t > ( across );
	to.rows = static_cast < int32_t > ( rows );
	to.down = static_cast < int32_t > ( down );

	if ( avc_flag ( from ) ) {

		int32_t wide = to.chroma == 1 || to.chroma == 2 ? 2 : 1;
		int32_t high = ( to.chroma == 1 ? 2 : 1 ) * ( to.frames_only ? 1 : 2 );
		int64_t left = avc_number ( from ) * static_cast < int64_t > ( wide );
		int64_t right = avc_number ( from ) * static_cast < int64_t > ( wide );
		int64_t top = avc_number ( from ) * static_cast < int64_t > ( high );
		int64_t bottom = avc_number ( from ) * static_cast < int64_t > ( high );

		if ( left + right >= across * 16 || top + bottom >= down * 16 )
			return false;

		to.left = static_cast < int32_t > ( left );
		to.right = static_cast < int32_t > ( right );
		to.top = static_cast < int32_t > ( top );
		to.bottom = static_cast < int32_t > ( bottom );

	}

	if ( avc_flag ( from ) )
		avc_colors_read ( to, from );

	return true;

}

void films::avc_colors_read ( avc_rules& to, avc_bits& from ) {

	if ( avc_flag ( from ) && avc_take ( from, 8 ) == AVC_SHAPE_GIVEN )
		avc_skip ( from, 32 );

	if ( avc_flag ( from ) )
		avc_skip ( from, 1 );

	if ( !avc_flag ( from ) )
		return;

	avc_skip ( from, 3 );

	bool full = avc_flag ( from );
	int32_t matrix = 2;

	if ( avc_flag ( from ) ) {

		avc_skip ( from, 16 );
		matrix = static_cast < int32_t > ( avc_take ( from, 8 ) );

	}

	if ( from.over )
		return;

	to.full = full;
	to.space = matrix == 0 && to.chroma == 3 ? 7 : matrix == 1 ? 2 : matrix == 5 || matrix == 6 ? 1 : matrix == 7 ? 4 : matrix == 9 || matrix == 10 ? 5 : 0;

}

void films::avc_list_read ( uint8_t* to, int32_t size, avc_list& kind, avc_bits& from ) {

	int32_t last = 8;
	int32_t next = 8;

	kind = avc_list::GIVEN;

	for ( int32_t i = 0; i < size; i++ ) {

		if ( next != 0 ) {

			next = ( last + avc_signed ( from ) ) & 255;

			if ( i == 0 && next == 0 )
				kind = avc_list::USUAL;

		}

		last = next == 0 ? last : next;
		to [ i ] = static_cast < uint8_t > ( last );

	}

}

uint8_t* films::avc_list_place ( avc_scales& in, int32_t which ) {

	return which < AVC_WIDE_LISTS ? in.small [ which ] : in.wide [ which - AVC_WIDE_LISTS ];

}

const uint8_t* films::avc_list_usual ( int32_t which ) {

	if ( which < AVC_WIDE_LISTS )
		return which < 3 ? avc_scale_4_inside : avc_scale_4_moved;

	return which & 1 ? avc_scale_8_moved : avc_scale_8_inside;

}

void films::avc_listing_read ( avc_listing& to, avc_bits& from, int32_t count ) {

	for ( int32_t i = 0; i < count; i++ )
		if ( avc_flag ( from ) )
			avc_list_read ( avc_list_place ( to.scales, i ), i < AVC_WIDE_LISTS ? 16 : 64, to.kinds [ i ], from );

}

void films::avc_listing_settle ( const avc_listing& from, const avc_scales* before, avc_scales& to ) {

	avc_scales given = from.scales;
	avc_scales earlier;

	if ( before )
		earlier = *before;

	for ( int32_t i = 0; i < 12; i++ ) {

		int32_t size = i < AVC_WIDE_LISTS ? 16 : 64;
		uint8_t* out = avc_list_place ( to, i );
		bool first = i == 0 || i == 3 || i == 6 || i == 7;
		const uint8_t* source = avc_list_usual ( i );

		if ( from.kinds [ i ] == avc_list::GIVEN )
			source = avc_list_place ( given, i );
		else if ( from.kinds [ i ] == avc_list::AS_BEFORE && !first )
			source = avc_list_place ( to, i < AVC_WIDE_LISTS ? i - 1 : i - 2 );
		else if ( from.kinds [ i ] == avc_list::AS_BEFORE && before )
			source = avc_list_place ( earlier, i );

		stock::bytes_move ( out, source, size );

	}

}

bool films::avc_looks_read ( avc_decoder& of, avc_bits& from, stock::text& why ) {

	int32_t which = avc_number ( from );
	avc_looks made;

	made.rules = avc_number ( from );
	why = stock::text ( "an H.264 stream has a damaged start" );

	if ( from.over || which >= AVC_LOOKS_MOST || made.rules >= AVC_RULES_MOST )
		return false;

	made.by_chance = avc_flag ( from );
	made.order_more = avc_flag ( from );

	int32_t more = avc_number ( from );

	if ( more >= AVC_GROUPS_MOST )
		return false;

	made.groups = more + 1;

	if ( more > 0 && !avc_groups_read ( made, from ) )
		return false;

	for ( int32_t& one : made.counts )
		one = stock::min ( avc_number ( from ), AVC_LIST_MOST ) + 1;

	made.weighted = avc_flag ( from );
	made.weighted_both = static_cast < int32_t > ( avc_take ( from, 2 ) );
	made.quant = 26 + stock::clamp ( avc_signed ( from ), -100, 100 );
	avc_signed ( from );
	made.offsets [ 0 ] = avc_signed ( from );
	made.offsets [ 1 ] = made.offsets [ 0 ];
	made.smooth_control = avc_flag ( from );
	made.inside_only = avc_flag ( from );
	made.spare = avc_flag ( from );

	if ( avc_more ( from ) ) {

		made.wide = avc_flag ( from );
		made.listing.set = avc_flag ( from );

		if ( made.listing.set )
			avc_listing_read ( made.listing, from, 6 + ( made.wide ? of.rules [ made.rules ].chroma == 3 ? 6 : 2 : 0 ) );

		made.offsets [ 1 ] = avc_signed ( from );

	}

	for ( int32_t i = 0; i < 2; i++ )
		if ( made.counts [ i ] > AVC_LIST_MOST || stock::clamp ( made.offsets [ i ], -AVC_OFFSET_MOST, AVC_OFFSET_MOST ) != made.offsets [ i ] )
			return false;

	if ( from.over || made.weighted_both > 2 )
		return false;

	made.set = true;
	of.looks [ which ] = stock::move ( made );
	why = stock::text ( );

	return true;

}

bool films::avc_groups_read ( avc_looks& to, avc_bits& from ) {

	to.group_kind = avc_number ( from );

	if ( to.group_kind == 0 )
		for ( int32_t i = 0; i < to.groups; i++ )
			to.group_runs [ i ] = stock::min ( avc_number ( from ), AVC_UNITS_MOST ) + 1;

	if ( to.group_kind == 2 ) {

		for ( int32_t i = 0; i < to.groups - 1; i++ ) {

			to.group_from [ i ] = avc_number ( from );
			to.group_to [ i ] = avc_number ( from );

		}

	}

	if ( to.group_kind >= 3 && to.group_kind <= 5 ) {

		to.group_back = avc_flag ( from );
		to.group_rate = stock::min ( avc_number ( from ), AVC_UNITS_MOST ) + 1;

		if ( to.groups != 2 )
			return false;

	}

	if ( to.group_kind == 6 ) {

		int32_t count = avc_number ( from );
		int32_t width = to.groups > 4 ? 3 : to.groups > 2 ? 2 : 1;

		if ( count >= AVC_UNITS_MOST )
			return false;

		to.group_map.resize ( count + 1 );

		for ( uint8_t& one : to.group_map ) {

			one = static_cast < uint8_t > ( avc_take ( from, width ) );

			if ( from.over )
				return false;

		}

	}

	return to.group_kind <= 6 && !from.over;

}

void films::avc_groups_make ( avc_decoder& of, const avc_head& head ) {

	const avc_looks& look = of.look;
	int32_t across = of.now.across;
	int32_t down = of.now.rows;
	int32_t count = across * down;
	int32_t turned = look.group_back ? 1 : 0;
	int32_t first = static_cast < int32_t > ( stock::min < int64_t > ( static_cast < int64_t > ( head.group_step ) * look.group_rate, count ) );
	int32_t above = turned ? count - first : first;

	of.groups.fill ( count, static_cast < uint8_t > ( 0 ) );

	if ( look.groups < 2 )
		return;

	if ( look.group_kind == 0 ) {

		for ( int32_t i = 0, group = 0; i < count; group = ( group + 1 ) % look.groups )
			for ( int32_t k = 0; k < look.group_runs [ group ] && i < count; k++ )
				of.groups [ i++ ] = static_cast < uint8_t > ( group );

	} else if ( look.group_kind == 1 ) {

		for ( int32_t i = 0; i < count; i++ )
			of.groups [ i ] = static_cast < uint8_t > ( ( i % across + ( i / across * look.groups ) / 2 ) % look.groups );

	} else if ( look.group_kind == 2 ) {

		of.groups.fill ( count, static_cast < uint8_t > ( look.groups - 1 ) );

		for ( int32_t group = look.groups - 2; group >= 0; group-- )
			for ( int32_t y = look.group_from [ group ] / across; y <= look.group_to [ group ] / across && y < down; y++ )
				for ( int32_t x = look.group_from [ group ] % across; x <= look.group_to [ group ] % across; x++ )
					of.groups [ y * across + x ] = static_cast < uint8_t > ( group );

	} else if ( look.group_kind == 3 )
		avc_groups_box ( of.groups, across, down, turned, first );
	else if ( look.group_kind == 4 ) {

		for ( int32_t i = 0; i < count; i++ )
			of.groups [ i ] = static_cast < uint8_t > ( i < above ? turned : 1 - turned );

	} else if ( look.group_kind == 5 ) {

		for ( int32_t i = 0; i < count; i++ )
			of.groups [ i ] = static_cast < uint8_t > ( i % across * down + i / across < above ? turned : 1 - turned );

	} else
		for ( int32_t i = 0; i < stock::min ( count, look.group_map.count ( ) ); i++ )
			of.groups [ i ] = look.group_map [ i ];

}

void films::avc_groups_box ( stock::list < uint8_t >& to, int32_t across, int32_t down, int32_t turned, int32_t count ) {

	int32_t x = ( across - turned ) / 2;
	int32_t y = ( down - turned ) / 2;
	int32_t left = x;
	int32_t right = x;
	int32_t top = y;
	int32_t bottom = y;
	int32_t side = turned - 1;
	int32_t fall = turned;

	stock::bytes_fill ( to.data ( ), 1, to.count ( ) );

	for ( int32_t done = 0; done < count; ) {

		uint8_t& here = to [ y * across + x ];

		done += here;
		here = 0;

		if ( side == -1 && x == left ) {

			left = stock::max ( left - 1, 0 );
			x = left;
			side = 0;
			fall = 2 * turned - 1;

		} else if ( side == 1 && x == right ) {

			right = stock::min ( right + 1, across - 1 );
			x = right;
			side = 0;
			fall = 1 - 2 * turned;

		} else if ( fall == -1 && y == top ) {

			top = stock::max ( top - 1, 0 );
			y = top;
			side = 1 - 2 * turned;
			fall = 0;

		} else if ( fall == 1 && y == bottom ) {

			bottom = stock::min ( bottom + 1, down - 1 );
			y = bottom;
			side = 2 * turned - 1;
			fall = 0;

		} else {

			x += side;
			y += fall;

		}

	}

}