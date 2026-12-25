#include "films/hevc/heading/heading.h"
#include "films/hevc/sets/sets.h"
#include "stock/essentials/basics/basics.h"

bool films::hevc_kind_starts ( int32_t type ) {

	return type >= HEVC_KIND_BROKEN_FIRST && type <= HEVC_KIND_START_LAST;

}

bool films::hevc_kind_fresh ( int32_t type ) {

	return type == HEVC_KIND_FRESH_FIRST || type == HEVC_KIND_FRESH_LAST;

}

bool films::hevc_kind_lost ( int32_t type ) {

	return type == HEVC_KIND_LOST_FIRST || type == HEVC_KIND_LEADING_LAST;

}

bool films::hevc_kind_steady ( int32_t type ) {

	bool leading = type >= HEVC_KIND_LEADING_FIRST && type <= HEVC_KIND_LEADING_LAST;

	return !leading && ( type >= HEVC_KIND_BROKEN_FIRST || ( type & 1 ) != 0 );

}

int32_t films::hevc_past_used ( const hevc_head& of ) {

	int32_t used = 0;

	for ( int32_t side = 0; side < 2; side++ )
		for ( int32_t i = 0; i < of.past.counts [ side ]; i++ )
			used += of.past.used [ side ] [ i ] ? 1 : 0;

	for ( int32_t i = 0; i < of.far_count; i++ )
		used += of.far [ i ].used ? 1 : 0;

	return used;

}

bool films::hevc_head_read ( const hevc_decoder& of, int32_t type, int32_t layer, avc_bits& from, hevc_head& to, stock::text& why ) {

	bool first = avc_flag ( from );

	why = stock::text ( "a picture of an H.265 film is damaged" );

	if ( hevc_kind_starts ( type ) )
		avc_skip ( from, 1 );

	int32_t which = avc_number ( from );

	if ( from.over || which >= HEVC_LOOKS_MOST || ( !first && ( !of.open || which != of.slices [ 0 ]->head.looks ) ) )
		return false;

	const hevc_looks& look = first ? of.looks [ which ] : of.look;
	const hevc_rules& rules = first ? of.rules [ look.rules ] : of.now;

	if ( !look.set || !rules.set )
		return false;

	bool dependent = false;
	int32_t at = 0;

	if ( !first ) {

		dependent = look.dependent && avc_flag ( from );
		at = static_cast < int32_t > ( avc_take ( from, hevc_width ( rules.across * rules.down ) ) );

	}

	if ( from.over || at >= rules.across * rules.down )
		return false;

	if ( dependent )
		to = of.slices [ of.slice_count - 1 ]->head;
	else
		to = hevc_head { };

	to.type = type;
	to.layer = layer;
	to.first = first;
	to.dependent = dependent;
	to.at = at;
	to.looks = which;

	if ( ( !dependent && !hevc_head_slice ( rules, look, from, to ) ) || !hevc_head_end ( look, from ) )
		return false;

	why = stock::text ( );

	return true;

}

bool films::hevc_head_slice ( const hevc_rules& rules, const hevc_looks& look, avc_bits& from, hevc_head& to ) {

	avc_skip ( from, look.spare_bits );

	int32_t kind = avc_number ( from );

	if ( from.over || kind > 2 )
		return false;

	to.kind = static_cast < hevc_slice_kind > ( kind );
	to.shown = !look.shown_told || avc_flag ( from );

	if ( !hevc_kind_fresh ( to.type ) && !hevc_head_past ( rules, from, to ) )
		return false;

	if ( rules.offsets ) {

		to.offsets_luma = avc_flag ( from );
		to.offsets_chroma = rules.chroma != 0 && avc_flag ( from );

	}

	if ( to.kind != hevc_slice_kind::I && !hevc_head_lists ( rules, look, from, to ) )
		return false;

	to.quant = look.quant + stock::clamp ( avc_signed ( from ), -200, 200 );

	for ( int32_t i = 0; i < 2; i++ )
		to.offsets [ i ] = look.offsets [ i ];

	if ( look.offsets_told )
		for ( int32_t& one : to.offsets )
			one = stock::clamp ( one + stock::clamp ( avc_signed ( from ), -HEVC_OFFSET_MOST, HEVC_OFFSET_MOST ), -HEVC_OFFSET_MOST, HEVC_OFFSET_MOST );

	to.chroma_told = look.chroma_told && avc_flag ( from );
	to.smooth_off = look.smooth_off;
	to.smooth_b = look.smooth_b;
	to.smooth_t = look.smooth_t;

	if ( look.smooth_told && avc_flag ( from ) ) {

		to.smooth_off = avc_flag ( from );

		if ( !to.smooth_off ) {

			to.smooth_b = stock::clamp ( avc_signed ( from ), -6, 6 ) * 2;
			to.smooth_t = stock::clamp ( avc_signed ( from ), -6, 6 ) * 2;

		}

	}

	to.across = look.across_slices;

	if ( look.across_slices && ( to.offsets_luma || to.offsets_chroma || !to.smooth_off ) )
		to.across = avc_flag ( from );

	return !from.over && to.quant <= 51 && to.quant >= -6 * ( rules.depth - 8 );

}

bool films::hevc_head_past ( const hevc_rules& rules, avc_bits& from, hevc_head& to ) {

	to.order = static_cast < int32_t > ( avc_take ( from, rules.order_bits ) );

	if ( avc_flag ( from ) ) {

		int32_t which = static_cast < int32_t > ( avc_take ( from, hevc_width ( rules.set_count ) ) );

		if ( which >= rules.set_count )
			return false;

		to.past = rules.sets [ which ];

	} else if ( !hevc_past_read ( rules, rules.set_count, from, to.past ) )
		return false;

	if ( rules.far ) {

		int32_t known = rules.far_count > 0 ? avc_number ( from ) : 0;
		int32_t own = avc_number ( from );

		if ( from.over || known > rules.far_count || own > HEVC_PAST_MOST || known + own + to.past.counts [ 0 ] + to.past.counts [ 1 ] > HEVC_PAST_MOST )
			return false;

		to.far_count = known + own;

		for ( int32_t i = 0; i < to.far_count; i++ ) {

			hevc_far& one = to.far [ i ];

			if ( i < known ) {

				int32_t which = static_cast < int32_t > ( avc_take ( from, hevc_width ( rules.far_count ) ) );

				if ( which >= rules.far_count )
					return false;

				one.order = rules.far_orders [ which ];
				one.used = rules.far_used [ which ];

			} else {

				one.order = static_cast < int32_t > ( avc_take ( from, rules.order_bits ) );
				one.used = avc_flag ( from );

			}

			one.whole = avc_flag ( from );
			one.cycles = one.whole ? avc_number ( from ) : 0;

			if ( from.over || one.cycles > HEVC_CYCLES_MOST )
				return false;

			if ( i > 0 && i != known )
				one.cycles = stock::min ( one.cycles + to.far [ i - 1 ].cycles, HEVC_CYCLES_MOST );

		}

	}

	to.past_moves = rules.past_moves && avc_flag ( from );

	return !from.over;

}

bool films::hevc_head_lists ( const hevc_rules& rules, const hevc_looks& look, avc_bits& from, hevc_head& to ) {

	int32_t lists = to.kind == hevc_slice_kind::B ? 2 : 1;
	int32_t used = hevc_past_used ( to );
	bool told = avc_flag ( from );

	for ( int32_t list = 0; list < lists; list++ ) {

		to.counts [ list ] = told ? stock::min ( avc_number ( from ), HEVC_LIST_MOST ) + 1 : look.counts [ list ];

		if ( to.counts [ list ] >= HEVC_LIST_MOST )
			return false;

	}

	if ( used == 0 )
		return false;

	if ( look.lists_told && used > 1 ) {

		for ( int32_t list = 0; list < lists; list++ ) {

			to.listed [ list ] = avc_flag ( from );

			for ( int32_t i = 0; i < to.counts [ list ] && to.listed [ list ]; i++ ) {

				to.entries [ list ] [ i ] = static_cast < int32_t > ( avc_take ( from, hevc_width ( used ) ) );

				if ( to.entries [ list ] [ i ] >= used )
					return false;

			}

		}

	}

	to.second_still = lists == 2 && avc_flag ( from );
	to.chance_flip = look.chance_told && avc_flag ( from );

	if ( to.past_moves ) {

		to.beside_list = lists == 2 && !avc_flag ( from ) ? 1 : 0;
		to.beside_ref = to.counts [ to.beside_list ] > 1 ? avc_number ( from ) : 0;

		if ( to.beside_ref >= to.counts [ to.beside_list ] )
			return false;

	}

	to.weighted = lists == 2 ? look.weighted_both : look.weighted;

	if ( to.weighted && !hevc_head_weights ( rules, from, to ) )
		return false;

	to.merges = 5 - stock::min ( avc_number ( from ), 5 );

	return !from.over && to.merges > 0;

}

bool films::hevc_head_weights ( const hevc_rules& rules, avc_bits& from, hevc_head& to ) {

	int32_t half = rules.fine_offsets ? 1 << ( rules.depth - 1 ) : 128;
	int32_t scale = rules.fine_offsets ? 1 : 1 << ( rules.depth - 8 );

	to.weight_bits [ 0 ] = avc_number ( from );
	to.weight_bits [ 1 ] = to.weight_bits [ 0 ];

	if ( from.over || to.weight_bits [ 0 ] > HEVC_WEIGHT_BITS_MOST )
		return false;

	if ( rules.chroma != 0 )
		to.weight_bits [ 1 ] += stock::clamp ( avc_signed ( from ), -8, 8 );

	if ( to.weight_bits [ 1 ] < 0 || to.weight_bits [ 1 ] > HEVC_WEIGHT_BITS_MOST )
		return false;

	for ( int32_t list = 0; list < ( to.kind == hevc_slice_kind::B ? 2 : 1 ); list++ ) {

		bool luma [ HEVC_LIST_MOST ] = { };
		bool chroma [ HEVC_LIST_MOST ] = { };

		for ( int32_t i = 0; i < to.counts [ list ]; i++ )
			luma [ i ] = avc_flag ( from );

		for ( int32_t i = 0; i < to.counts [ list ] && rules.chroma != 0; i++ )
			chroma [ i ] = avc_flag ( from );

		for ( int32_t i = 0; i < to.counts [ list ]; i++ ) {

			hevc_weight* out = to.weights [ list ] [ i ];

			for ( int32_t plane = 0; plane < 3; plane++ ) {

				int32_t bits = to.weight_bits [ plane > 0 ? 1 : 0 ];

				out [ plane ] = hevc_weight { 1 << bits, 0 };

				if ( !( plane == 0 ? luma [ i ] : chroma [ i ] ) )
					continue;

				out [ plane ].weight += stock::clamp ( avc_signed ( from ), -128, 127 );

				int32_t offset = stock::clamp ( avc_signed ( from ), -4 * half, 4 * half - 1 );

				if ( plane > 0 )
					offset = half + offset - ( ( half * out [ plane ].weight ) >> bits );

				out [ plane ].offset = stock::clamp ( offset, -half, half - 1 ) * scale;

			}

		}

	}

	return !from.over;

}

bool films::hevc_head_end ( const hevc_looks& look, avc_bits& from ) {

	if ( look.tiled || look.rows_apart ) {

		int32_t count = avc_number ( from );

		if ( from.over || count > from.size )
			return false;

		if ( count > 0 ) {

			int32_t width = avc_number ( from ) + 1;

			if ( width > 32 )
				return false;

			for ( int32_t i = 0; i < count; i++ )
				avc_skip ( from, width );

		}

	}

	if ( look.head_more ) {

		int32_t count = avc_number ( from );

		if ( from.over || count > HEVC_HEAD_MORE_MOST )
			return false;

		avc_skip ( from, count * 8 );

	}

	avc_skip ( from, 1 );
	avc_even ( from );

	return !from.over;

}