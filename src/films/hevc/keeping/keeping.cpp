#include "films/hevc/keeping/keeping.h"
#include "films/hevc/heading/heading.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

void films::hevc_planes_make ( const hevc_decoder& of, hevc_picture& to ) {

	int32_t wide = of.now.across << of.now.unit;
	int32_t high = of.now.down << of.now.unit;

	for ( int32_t plane = 0; plane < 3; plane++ )
		to.planes [ plane ].resize ( plane == 0 ? wide * high : of.now.chroma == 0 ? 0 : of.strides [ plane ] * ( high >> of.shift_down ) );

	to.motions.fill ( ( wide >> 2 ) * ( high >> 2 ), hevc_motion { } );
	to.slices.fill ( of.now.across * of.now.down, -1 );
	to.names.clear ( );

}

int32_t films::hevc_order_make ( hevc_decoder& of, const hevc_head& head ) {

	hevc_past& past = of.past;
	int32_t most = 1 << of.now.order_bits;
	uint32_t high = static_cast < uint32_t > ( past.high );

	if ( past.leaving && hevc_kind_starts ( head.type ) )
		high = 0;
	else if ( head.order < past.low && past.low - head.order >= most / 2 )
		high += static_cast < uint32_t > ( most );
	else if ( head.order > past.low && head.order - past.low > most / 2 )
		high -= static_cast < uint32_t > ( most );

	if ( head.layer == 0 && hevc_kind_steady ( head.type ) ) {

		past.high = static_cast < int32_t > ( high );
		past.low = head.order;

	}

	return static_cast < int32_t > ( high + static_cast < uint32_t > ( head.order ) );

}

void films::hevc_kept_forget ( hevc_decoder& of ) {

	for ( hevc_picture& one : of.pictures ) {

		one.near = false;
		one.far = false;

	}

}

int32_t films::hevc_slot_take ( hevc_decoder& of ) {

	int32_t best = -1;

	for ( int32_t i = 0; i < HEVC_PICTURES; i++ ) {

		const hevc_picture& one = of.pictures [ i ];

		if ( !one.near && !one.far && ( best < 0 || one.serial < of.pictures [ best ].serial ) )
			best = i;

	}

	return stock::max ( best, 0 );

}

int32_t films::hevc_kept_find ( const hevc_decoder& of, int32_t order, int32_t mask, bool near_only ) {

	int32_t best = -1;

	for ( int32_t i = 0; i < HEVC_PICTURES; i++ ) {

		const hevc_picture& one = of.pictures [ i ];

		if ( ( one.near || ( one.far && !near_only ) ) && ( one.order & mask ) == order && ( best < 0 || one.serial > of.pictures [ best ].serial ) )
			best = i;

	}

	return best;

}

int32_t films::hevc_kept_latest ( const hevc_decoder& of ) {

	int32_t best = -1;

	for ( int32_t i = 0; i < HEVC_PICTURES; i++ )
		if ( of.pictures [ i ].serial > 0 && ( best < 0 || of.pictures [ i ].serial > of.pictures [ best ].serial ) )
			best = i;

	return best;

}

int32_t films::hevc_kept_guess ( hevc_decoder& of, int32_t order, bool far ) {

	int32_t latest = hevc_kept_latest ( of );
	int32_t slot = hevc_slot_take ( of );
	hevc_picture& made = of.pictures [ slot ];

	if ( latest != slot ) {

		hevc_planes_make ( of, made );

		for ( int32_t plane = 0; plane < 3; plane++ ) {

			int32_t count = made.planes [ plane ].count ( );

			if ( latest >= 0 && of.pictures [ latest ].planes [ plane ].count ( ) == count )
				stock::bytes_copy ( made.planes [ plane ].data ( ), of.pictures [ latest ].planes [ plane ].data ( ), count * 2ll );
			else
				made.planes [ plane ].fill ( count, static_cast < uint16_t > ( 1 << ( of.now.depth - 1 ) ) );

		}

	} else {

		made.motions.fill ( made.motions.count ( ), hevc_motion { } );
		made.slices.fill ( made.slices.count ( ), -1 );

	}

	made.order = order;
	made.serial = ++of.serial;
	made.near = !far;
	made.far = far;

	return slot;

}

void films::hevc_kept_settle ( hevc_decoder& of, const hevc_head& head, int32_t order ) {

	int32_t near [ HEVC_PAST_MOST ] = { };
	int32_t far [ HEVC_FAR_MOST ] = { };
	int32_t far_orders [ HEVC_FAR_MOST ] = { };
	bool keep [ HEVC_PICTURES ] = { };
	bool keep_far [ HEVC_PICTURES ] = { };
	int32_t mask = ( 1 << of.now.order_bits ) - 1;
	int32_t count = 0;

	of.near_before = 0;
	of.near_after = 0;
	of.near_far = 0;

	for ( int32_t i = 0; i < head.far_count; i++ ) {

		const hevc_far& one = head.far [ i ];
		uint32_t wanted = static_cast < uint32_t > ( one.order );

		if ( one.whole )
			wanted += static_cast < uint32_t > ( order & ~mask ) - ( static_cast < uint32_t > ( one.cycles ) << of.now.order_bits );

		far_orders [ i ] = static_cast < int32_t > ( wanted );
		far [ i ] = hevc_kept_find ( of, far_orders [ i ], one.whole ? -1 : mask, false );

		if ( far [ i ] >= 0 )
			keep_far [ far [ i ] ] = true;

	}

	for ( int32_t i = 0; i < HEVC_PICTURES; i++ ) {

		of.pictures [ i ].far = keep_far [ i ];
		of.pictures [ i ].near = of.pictures [ i ].near && !keep_far [ i ];

	}

	for ( int32_t side = 0; side < 2; side++ ) {

		for ( int32_t i = 0; i < head.past.counts [ side ]; i++ ) {

			near [ count ] = hevc_kept_find ( of, static_cast < int32_t > ( static_cast < uint32_t > ( order ) + static_cast < uint32_t > ( head.past.steps [ side ] [ i ] ) ), -1, true );

			if ( near [ count ] >= 0 )
				keep [ near [ count ] ] = true;

			count++;

		}

	}

	for ( int32_t i = 0; i < HEVC_PICTURES; i++ )
		of.pictures [ i ].near = of.pictures [ i ].near && keep [ i ];

	int32_t place = 0;

	count = 0;

	for ( int32_t side = 0; side < 2; side++ ) {

		for ( int32_t i = 0; i < head.past.counts [ side ]; i++, count++ ) {

			if ( !head.past.used [ side ] [ i ] )
				continue;

			if ( near [ count ] < 0 )
				near [ count ] = hevc_kept_guess ( of, static_cast < int32_t > ( static_cast < uint32_t > ( order ) + static_cast < uint32_t > ( head.past.steps [ side ] [ i ] ) ), false );

			of.candidates [ place++ ] = near [ count ];
			( side == 0 ? of.near_before : of.near_after )++;

		}

	}

	for ( int32_t i = 0; i < head.far_count; i++ ) {

		if ( !head.far [ i ].used )
			continue;

		if ( far [ i ] < 0 )
			far [ i ] = hevc_kept_guess ( of, far_orders [ i ], true );

		of.candidates [ place++ ] = far [ i ];
		of.near_far++;

	}

}

void films::hevc_lists_make ( hevc_decoder& of, hevc_slice& to ) {

	int32_t total = of.near_before + of.near_after + of.near_far;
	int32_t near = of.near_before + of.near_after;
	int32_t order = of.pictures [ of.current ].order;

	to.backward = false;
	to.beside = -1;
	to.names = hevc_names { };

	for ( int32_t list = 0; list < 2; list++ ) {

		for ( int32_t i = 0; i < to.head.counts [ list ] && total > 0; i++ ) {

			int32_t which = ( to.head.listed [ list ] ? to.head.entries [ list ] [ i ] : i ) % total;

			if ( list == 1 && which < near )
				which = which < of.near_after ? of.near_before + which : which - of.near_after;

			const hevc_picture& one = of.pictures [ of.candidates [ which ] ];

			to.pictures [ list ] [ i ] = of.candidates [ which ];
			to.names.orders [ list ] [ i ] = one.order;
			to.names.far [ list ] [ i ] = which >= near;
			to.backward = to.backward || one.order > order;

		}

	}

	if ( to.head.kind != hevc_slice_kind::I && to.head.past_moves )
		to.beside = to.pictures [ to.head.beside_list ] [ to.head.beside_ref ];

}