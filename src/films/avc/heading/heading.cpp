#include "films/avc/heading/heading.h"
#include "stock/essentials/basics/basics.h"

bool films::avc_head_read ( const avc_decoder& of, int32_t unit, int32_t keep, avc_bits& from, avc_head& out, stock::text& why ) {

	out = avc_head { };
	out.unit = unit;
	out.keep = keep;
	out.fresh = unit == AVC_UNIT_FRESH;
	out.first = avc_number ( from );

	int32_t kind = avc_number ( from ) % 5;

	out.looks = avc_number ( from );
	why = stock::text ( "an H.264 picture has a damaged start" );

	if ( from.over || out.looks >= AVC_LOOKS_MOST || !of.looks [ out.looks ].set || !of.rules [ of.looks [ out.looks ].rules ].set )
		return false;

	if ( kind > 2 ) {

		why = stock::text ( "it uses the switching pictures of H.264's Extended profile, which Lathe does not read" );
		return false;

	}

	const avc_looks& look = of.looks [ out.looks ];
	const avc_rules& rules = of.rules [ look.rules ];

	out.kind = static_cast < avc_slice_kind > ( kind );
	avc_head_place ( rules, look, from, out );

	if ( look.spare && avc_number ( from ) > 0 ) {

		why = stock::text ( );
		return false;

	}

	bool both = out.kind == avc_slice_kind::B;

	if ( both )
		out.far = !avc_flag ( from );

	if ( out.kind != avc_slice_kind::I ) {

		out.counts [ 0 ] = look.counts [ 0 ];
		out.counts [ 1 ] = both ? look.counts [ 1 ] : 0;

		if ( avc_flag ( from ) ) {

			out.counts [ 0 ] = stock::min ( avc_number ( from ), AVC_LIST_MOST ) + 1;

			if ( both )
				out.counts [ 1 ] = stock::min ( avc_number ( from ), AVC_LIST_MOST ) + 1;

		}

		int32_t most = out.parts == AVC_BOTH ? AVC_LIST_MOST / 2 : AVC_LIST_MOST;

		if ( out.counts [ 0 ] > most || out.counts [ 1 ] > most || !avc_head_orders ( from, out ) )
			return false;

		if ( both ? look.weighted_both == 1 : look.weighted ) {

			if ( !avc_head_weights ( rules, from, out ) )
				return false;

		}

	}

	if ( keep != 0 && !avc_head_marks ( from, out ) )
		return false;

	if ( look.by_chance && out.kind != avc_slice_kind::I )
		out.chance_set = avc_number ( from ) + 1;

	out.quant = look.quant + stock::clamp ( avc_signed ( from ), -200, 200 );

	if ( out.chance_set > 3 || out.quant < -6 * ( rules.depth - 8 ) || out.quant > 51 || !avc_head_smooth ( rules, look, from, out ) )
		return false;

	why = stock::text ( );

	return true;

}

void films::avc_head_place ( const avc_rules& rules, const avc_looks& look, avc_bits& from, avc_head& out ) {

	out.number = static_cast < int32_t > ( avc_take ( from, rules.number_bits ) );

	if ( !rules.frames_only && avc_flag ( from ) )
		out.parts = avc_flag ( from ) ? AVC_BOTTOM : AVC_TOP;

	if ( out.fresh )
		out.fresh_id = avc_number ( from );

	bool more = look.order_more && out.parts == AVC_BOTH;

	if ( rules.order_kind == 0 ) {

		out.order = static_cast < int32_t > ( avc_take ( from, rules.order_bits ) );
		out.order_step = more ? avc_signed ( from ) : 0;

	} else if ( rules.order_kind == 1 && !rules.order_still ) {

		out.order_steps [ 0 ] = avc_signed ( from );
		out.order_steps [ 1 ] = more ? avc_signed ( from ) : 0;

	}

}

bool films::avc_head_orders ( avc_bits& from, avc_head& out ) {

	for ( int32_t list = 0; list < ( out.kind == avc_slice_kind::B ? 2 : 1 ); list++ ) {

		if ( !avc_flag ( from ) )
			continue;

		for ( ;; ) {

			int32_t kind = avc_number ( from );

			if ( kind == 3 )
				break;

			if ( kind > 3 || from.over || out.order_counts [ list ] >= AVC_ORDERS_MOST )
				return false;

			avc_order& one = out.orders [ list ] [ out.order_counts [ list ]++ ];

			one.kind = kind;
			one.value = stock::min ( avc_number ( from ), 1 << 20 );

		}

	}

	return true;

}

bool films::avc_head_weights ( const avc_rules& rules, avc_bits& from, avc_head& out ) {

	out.weighted = true;
	out.weight_bits [ 0 ] = avc_number ( from );
	out.weight_bits [ 1 ] = rules.chroma != 0 ? avc_number ( from ) : 0;

	if ( out.weight_bits [ 0 ] > AVC_WEIGHT_BITS_MOST || out.weight_bits [ 1 ] > AVC_WEIGHT_BITS_MOST )
		return false;

	for ( int32_t list = 0; list < 2; list++ ) {

		for ( int32_t i = 0; i < out.counts [ list ]; i++ ) {

			bool given = false;

			for ( int32_t plane = 0; plane < ( rules.chroma != 0 ? 3 : 1 ); plane++ ) {

				avc_weight& one = out.weights [ list ] [ i ] [ plane ];

				one.weight = 1 << out.weight_bits [ plane > 0 ? 1 : 0 ];

				if ( plane < 2 )
					given = avc_flag ( from );

				if ( !given )
					continue;

				one.weight = stock::clamp ( avc_signed ( from ), -128, 128 );
				one.offset = stock::clamp ( avc_signed ( from ), -128, 128 );

			}

		}

	}

	return !from.over;

}

bool films::avc_head_marks ( avc_bits& from, avc_head& out ) {

	if ( out.fresh ) {

		avc_skip ( from, 1 );
		out.marked = avc_flag ( from );

		return true;

	}

	out.marked = avc_flag ( from );

	while ( out.marked ) {

		int32_t kind = avc_number ( from );

		if ( kind == 0 )
			break;

		if ( kind > 6 || from.over || out.mark_count >= AVC_MARKS_MOST )
			return false;

		avc_mark& one = out.marks [ out.mark_count++ ];

		one.kind = kind;

		if ( kind == 1 || kind == 2 || kind == 3 )
			one.number = stock::min ( avc_number ( from ), 1 << 20 );

		if ( kind == 3 || kind == 4 || kind == 6 )
			one.place = stock::min ( avc_number ( from ), 1 << 20 );

	}

	return true;

}

bool films::avc_head_smooth ( const avc_rules& rules, const avc_looks& look, avc_bits& from, avc_head& out ) {

	if ( look.smooth_control ) {

		out.smooth = avc_number ( from );

		if ( out.smooth > 2 )
			return false;

		if ( out.smooth != 1 ) {

			int32_t a = avc_signed ( from );
			int32_t b = avc_signed ( from );

			if ( stock::clamp ( a, -AVC_SMOOTH_MOST, AVC_SMOOTH_MOST ) != a || stock::clamp ( b, -AVC_SMOOTH_MOST, AVC_SMOOTH_MOST ) != b )
				return false;

			out.smooth_a = a * 2;
			out.smooth_b = b * 2;

		}

	}

	if ( look.groups > 1 && look.group_kind >= 3 && look.group_kind <= 5 ) {

		int32_t steps = ( rules.across * rules.rows + look.group_rate - 1 ) / look.group_rate;

		out.group_step = static_cast < int32_t > ( avc_take ( from, 32 - __builtin_clz ( static_cast < uint32_t > ( steps ) ) ) );

	}

	return !from.over;

}

bool films::avc_head_apart ( const avc_head& a, const avc_head& b ) {

	return a.number != b.number || a.looks != b.looks || a.parts != b.parts || ( a.keep == 0 ) != ( b.keep == 0 ) || a.fresh != b.fresh || a.fresh_id != b.fresh_id || a.order != b.order || a.order_step != b.order_step || a.order_steps [ 0 ] != b.order_steps [ 0 ] || a.order_steps [ 1 ] != b.order_steps [ 1 ];

}