#include "films/avc/lists/lists.h"
#include "films/avc/keeping/keeping.h"
#include "stock/essentials/basics/basics.h"

void films::avc_lists_make ( avc_decoder& of, avc_slice& to ) {

	const avc_head& head = to.head;
	bool both = head.kind == avc_slice_kind::B;
	avc_entries made [ 2 ];

	if ( head.kind == avc_slice_kind::I )
		return;

	avc_wrap ( of, head.number );
	avc_list_start ( of, head, both ? avc_sorting::BEFORE : avc_sorting::BY_NUMBER, made [ 0 ] );

	if ( both ) {

		avc_list_start ( of, head, avc_sorting::AFTER, made [ 1 ] );

		bool same = made [ 0 ].count == made [ 1 ].count && made [ 1 ].count > 1;

		for ( int32_t i = 0; i < made [ 0 ].count && same; i++ )
			same = made [ 0 ].all [ i ] == made [ 1 ].all [ i ];

		if ( same )
			stock::swap ( made [ 1 ].all [ 0 ], made [ 1 ].all [ 1 ] );

	}

	for ( int32_t list = 0; list < 2; list++ ) {

		for ( int32_t i = 0; i < AVC_LIST_MOST; i++ )
			to.lists [ list ] [ i ] = i < stock::min ( head.counts [ list ], made [ list ].count ) ? made [ list ].all [ i ] : avc_source { };

		if ( head.counts [ list ] == 0 )
			continue;

		avc_list_order ( of, head, list, to.lists [ list ] );
		avc_list_mend ( of, head.parts, head.counts [ list ], to.lists [ list ] );

	}

}

void films::avc_list_start ( const avc_decoder& of, const avc_head& head, avc_sorting by, avc_entries& out ) {

	avc_entries near;
	avc_entries far;

	avc_list_gather ( of, head, by, near );
	avc_list_gather ( of, head, avc_sorting::BY_PLACE, far );

	if ( head.parts != AVC_BOTH ) {

		avc_list_halves ( of, near, false, head.parts, out );
		avc_list_halves ( of, far, true, head.parts, out );

		return;

	}

	for ( int32_t i = 0; i < near.count; i++ )
		out.all [ out.count++ ] = near.all [ i ];

	for ( int32_t i = 0; i < far.count; i++ )
		out.all [ out.count++ ] = far.all [ i ];

}

bool films::avc_list_ahead ( const avc_decoder& of, avc_sorting by, int32_t now, int32_t a, int32_t b ) {

	const avc_picture& first = of.pictures [ a ];
	const avc_picture& second = of.pictures [ b ];

	if ( by == avc_sorting::BY_NUMBER )
		return first.wrapped > second.wrapped;

	if ( by == avc_sorting::BY_PLACE )
		return first.place < second.place;

	int32_t one = first.order ( first.parts );
	int32_t two = second.order ( second.parts );
	bool before = by == avc_sorting::BEFORE;
	bool first_side = before == ( one <= now );
	bool second_side = before == ( two <= now );

	if ( first_side != second_side )
		return first_side;

	return before == first_side ? one > two : one < two;

}

void films::avc_list_gather ( const avc_decoder& of, const avc_head& head, avc_sorting by, avc_entries& out ) {

	int32_t now = of.pictures [ of.current ].order ( head.parts );
	bool ordered = by == avc_sorting::BEFORE || by == avc_sorting::AFTER;

	for ( int32_t i = 0; i < AVC_PICTURES; i++ ) {

		const avc_picture& one = of.pictures [ i ];
		int32_t marks = by == avc_sorting::BY_PLACE ? one.far : one.near;
		bool whole = head.parts == AVC_BOTH;

		if ( whole ? marks != AVC_BOTH || i == of.current : marks == 0 )
			continue;

		if ( ordered && one.missing && of.now.order_kind == 0 )
			continue;

		int32_t at = out.count++;

		while ( at > 0 && avc_list_ahead ( of, by, now, i, out.all [ at - 1 ].picture ) ) {

			out.all [ at ] = out.all [ at - 1 ];
			at--;

		}

		out.all [ at ] = avc_source { i, AVC_BOTH };

	}

}

void films::avc_list_halves ( const avc_decoder& of, const avc_entries& from, bool far, int32_t parts, avc_entries& out ) {

	int32_t at [ 2 ] = { };
	int32_t wanted = parts;
	bool other_done = false;

	for ( ;; ) {

		int32_t& place = at [ wanted == parts ? 0 : 1 ];

		while ( place < from.count && ( ( far ? of.pictures [ from.all [ place ].picture ].far : of.pictures [ from.all [ place ].picture ].near ) & wanted ) == 0 )
			place++;

		bool found = place < from.count;

		if ( !found && other_done )
			return;

		if ( found )
			out.all [ out.count++ ] = avc_source { from.all [ place++ ].picture, wanted };

		if ( !found || !other_done )
			wanted = AVC_BOTH - wanted;

		other_done = other_done || !found;

	}

}

void films::avc_list_order ( const avc_decoder& of, const avc_head& head, int32_t list, avc_source* entries ) {

	bool halves = head.parts != AVC_BOTH;
	int32_t most = ( 1 << of.now.number_bits ) * ( halves ? 2 : 1 );
	int32_t now = halves ? 2 * head.number + 1 : head.number;
	int32_t guess = now;
	int32_t place = 0;

	for ( int32_t i = 0; i < head.order_counts [ list ] && place < head.counts [ list ]; i++ ) {

		const avc_order& one = head.orders [ list ] [ i ];
		bool far = one.kind == 2;
		int32_t number = one.value;
		avc_source found;

		if ( !far ) {

			int32_t step = one.value + 1;

			guess += one.kind == 0 ? -step : step;

			if ( guess < 0 )
				guess += most;
			else if ( guess >= most )
				guess -= most;

			number = guess > now ? guess - most : guess;

		}

		if ( !avc_source_find ( of, number, far, head.parts, found ) )
			continue;

		avc_source moved = found;

		for ( int32_t k = place; k < head.counts [ list ]; k++ ) {

			stock::swap ( moved, entries [ k ] );

			if ( moved == found )
				break;

		}

		place++;

	}

}

void films::avc_list_mend ( avc_decoder& of, int32_t parts, int32_t count, avc_source* entries ) {

	int32_t good = -1;

	for ( int32_t i = 0; i < count && good < 0; i++ )
		good = entries [ i ].picture;

	if ( good < 0 )
		good = avc_latest ( of );

	if ( good < 0 )
		good = avc_missing_make ( of, of.pictures [ of.current ].number );

	for ( int32_t i = 0; i < count; i++ ) {

		if ( entries [ i ].picture >= 0 )
			continue;

		entries [ i ].picture = good;
		entries [ i ].parts = parts == AVC_BOTH ? AVC_BOTH : good == of.current ? AVC_BOTH - parts : parts;

	}

}