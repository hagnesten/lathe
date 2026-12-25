#include "films/avc/keeping/keeping.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

int32_t films::avc_picture::order ( int32_t of ) const {

	return of == AVC_TOP ? orders [ 0 ] : of == AVC_BOTTOM ? orders [ 1 ] : stock::min ( orders [ 0 ], orders [ 1 ] );

}

int32_t films::avc_order_counted ( const avc_rules& rules, const avc_head& head, int32_t offset ) {

	int64_t steps = rules.order_count > 0 ? static_cast < int64_t > ( offset ) + head.number : 0;
	int64_t cycle = 0;
	int64_t made = 0;

	if ( head.keep == 0 && steps > 0 )
		steps--;

	for ( int32_t i = 0; i < rules.order_count; i++ )
		cycle += rules.orders [ i ];

	if ( steps > 0 ) {

		made = ( steps - 1 ) / rules.order_count * cycle;

		for ( int32_t i = 0; i <= ( steps - 1 ) % rules.order_count; i++ )
			made += rules.orders [ i ];

	}

	return static_cast < int32_t > ( made + ( head.keep == 0 ? rules.order_unkept : 0 ) );

}

void films::avc_order_make ( avc_decoder& of, const avc_head& head, int32_t* out ) {

	const avc_rules& rules = of.now;
	avc_past& past = of.past;
	int32_t top = 0;
	int32_t bottom = 0;

	if ( head.fresh )
		past = avc_past { };

	if ( rules.order_kind == 0 ) {

		int32_t most = 1 << rules.order_bits;
		int32_t high = past.high;

		if ( head.order < past.low && past.low - head.order >= most / 2 )
			high = static_cast < int32_t > ( static_cast < uint32_t > ( high ) + static_cast < uint32_t > ( most ) );
		else if ( head.order > past.low && head.order - past.low > most / 2 )
			high = static_cast < int32_t > ( static_cast < uint32_t > ( high ) - static_cast < uint32_t > ( most ) );

		top = static_cast < int32_t > ( static_cast < uint32_t > ( high ) + static_cast < uint32_t > ( head.order ) );
		bottom = static_cast < int32_t > ( static_cast < uint32_t > ( top ) + static_cast < uint32_t > ( head.order_step ) );

		if ( head.keep != 0 ) {

			past.high = high;
			past.low = head.order;

		}

	} else {

		if ( past.number > head.number )
			past.offset = static_cast < int32_t > ( static_cast < uint32_t > ( past.offset ) + ( 1u << rules.number_bits ) );

		if ( rules.order_kind == 1 ) {

			int64_t made = avc_order_counted ( rules, head, past.offset );

			top = static_cast < int32_t > ( made + head.order_steps [ 0 ] );
			bottom = static_cast < int32_t > ( ( head.parts == AVC_BOTH ? top : made + head.order_steps [ 0 ] ) + static_cast < int64_t > ( rules.order_between ) + head.order_steps [ 1 ] );

		} else {

			top = static_cast < int32_t > ( 2ll * ( static_cast < int64_t > ( past.offset ) + head.number ) - ( head.keep == 0 ? 1 : 0 ) );
			bottom = top;

		}

		past.number = head.number;

	}

	if ( head.parts & AVC_TOP )
		out [ 0 ] = top;

	if ( head.parts & AVC_BOTTOM )
		out [ 1 ] = bottom;

}

void films::avc_wrap ( avc_decoder& of, int32_t number ) {

	for ( avc_picture& one : of.pictures )
		one.wrapped = one.number > number ? one.number - ( 1 << of.now.number_bits ) : one.number;

}

int32_t films::avc_slot_take ( avc_decoder& of ) {

	int32_t oldest = -1;

	for ( int32_t i = 0; i < AVC_PICTURES; i++ ) {

		const avc_picture& one = of.pictures [ i ];

		if ( i == of.current )
			continue;

		if ( one.near == 0 && one.far == 0 )
			return i;

		if ( oldest < 0 || one.serial < of.pictures [ oldest ].serial )
			oldest = i;

	}

	return oldest;

}

void films::avc_planes_make ( avc_decoder& of, avc_picture& to ) {

	for ( int32_t plane = 0; plane < ( of.now.chroma == 0 ? 1 : 3 ); plane++ )
		to.planes [ plane ].resize ( of.strides [ plane ] * of.now.down * ( plane == 0 ? 16 : of.chroma_high ) );

	to.squares.resize ( of.now.across * of.now.down );

}

int32_t films::avc_latest ( const avc_decoder& of ) {

	int32_t best = -1;

	for ( int32_t i = 0; i < AVC_PICTURES; i++ ) {

		const avc_picture& one = of.pictures [ i ];

		if ( i != of.current && ( one.near | one.far ) == AVC_BOTH && one.parts == AVC_BOTH && ( best < 0 || one.serial > of.pictures [ best ].serial ) )
			best = i;

	}

	return best;

}

int32_t films::avc_missing_make ( avc_decoder& of, int32_t number ) {

	int32_t latest = avc_latest ( of );
	int32_t slot = avc_slot_take ( of );
	avc_picture& made = of.pictures [ slot ];

	avc_planes_make ( of, made );

	for ( int32_t plane = 0; plane < ( of.now.chroma == 0 ? 1 : 3 ); plane++ ) {

		if ( latest >= 0 && latest != slot )
			stock::bytes_copy ( made.planes [ plane ].data ( ), of.pictures [ latest ].planes [ plane ].data ( ), static_cast < int64_t > ( made.planes [ plane ].count ( ) ) * 2 );
		else
			made.planes [ plane ].fill ( made.planes [ plane ].count ( ), static_cast < uint16_t > ( 1 << ( of.now.depth - 1 ) ) );

	}

	made.number = number;
	made.wrapped = number;
	made.serial = ++of.serial;
	made.parts = AVC_BOTH;
	made.near = AVC_BOTH;
	made.far = 0;
	made.coding = avc_coding::NONE;
	made.missing = true;

	return slot;

}

void films::avc_gaps_fill ( avc_decoder& of, const avc_head& head ) {

	int32_t most = 1 << of.now.number_bits;
	int32_t next = ( of.past.kept_number + 1 ) % most;
	int32_t left = ( head.number - next + most ) % most;

	if ( head.fresh || head.number == of.past.kept_number || left == 0 )
		return;

	for ( ; left > 0; left--, next = ( next + 1 ) % most ) {

		avc_head gap;

		gap.keep = 1;
		gap.number = next;

		int32_t orders [ 2 ] = { };

		if ( of.now.order_kind != 0 )
			avc_order_make ( of, gap, orders );

		of.past.kept_number = next;

		if ( left > stock::max ( of.now.kept, 1 ) )
			continue;

		avc_wrap ( of, next );
		avc_slide ( of );

		int32_t made = avc_missing_make ( of, next );

		of.pictures [ made ].orders [ 0 ] = orders [ 0 ];
		of.pictures [ made ].orders [ 1 ] = orders [ 1 ];

	}

}

void films::avc_slide ( avc_decoder& of ) {

	for ( ;; ) {

		int32_t count = 0;
		int32_t least = -1;

		for ( int32_t i = 0; i < AVC_PICTURES; i++ ) {

			const avc_picture& one = of.pictures [ i ];

			if ( i == of.current || ( one.near | one.far ) == 0 )
				continue;

			count++;

			if ( one.near != 0 && ( least < 0 || one.wrapped < of.pictures [ least ].wrapped ) )
				least = i;

		}

		if ( count < stock::max ( of.now.kept, 1 ) || least < 0 )
			return;

		of.pictures [ least ].near = 0;
		of.pictures [ least ].far = 0;

	}

}

int32_t films::avc_source_number ( const avc_decoder& of, const avc_source& one, bool far, int32_t parts ) {

	const avc_picture& picture = of.pictures [ one.picture ];
	int32_t number = far ? picture.place : picture.wrapped;

	return parts == AVC_BOTH ? number : 2 * number + ( one.parts == parts ? 1 : 0 );

}

bool films::avc_source_find ( const avc_decoder& of, int32_t number, bool far, int32_t parts, avc_source& out ) {

	for ( int32_t i = 0; i < AVC_PICTURES; i++ ) {

		const avc_picture& picture = of.pictures [ i ];
		int32_t marks = far ? picture.far : picture.near;

		for ( int32_t half = parts == AVC_BOTH ? AVC_BOTH : AVC_TOP; half <= ( parts == AVC_BOTH ? AVC_BOTH : AVC_BOTTOM ); half++ ) {

			avc_source one { i, half };

			if ( ( marks & half ) != half || ( i == of.current && ( parts == AVC_BOTH || half == parts ) ) || avc_source_number ( of, one, far, parts ) != number )
				continue;

			out = one;

			return true;

		}

	}

	return false;

}

void films::avc_far_free ( avc_decoder& of, int32_t place, int32_t but ) {

	for ( int32_t i = 0; i < AVC_PICTURES; i++ )
		if ( i != but && of.pictures [ i ].far != 0 && of.pictures [ i ].place == place )
			of.pictures [ i ].far = 0;

}

void films::avc_mark_apply ( avc_decoder& of, const avc_head& head, const avc_mark& mark ) {

	bool halves = head.parts != AVC_BOTH;
	int32_t number = ( halves ? 2 * head.number + 1 : head.number ) - mark.number - 1;
	avc_source one;

	if ( ( mark.kind == 1 || mark.kind == 3 ) && avc_source_find ( of, number, false, head.parts, one ) ) {

		avc_picture& picture = of.pictures [ one.picture ];

		picture.near &= ~one.parts;

		if ( mark.kind == 3 ) {

			avc_far_free ( of, mark.place, one.picture );
			picture.far = picture.far != 0 && picture.place != mark.place ? one.parts : picture.far | one.parts;
			picture.place = mark.place;

		}

	}

	if ( mark.kind == 2 && avc_source_find ( of, mark.number, true, head.parts, one ) )
		of.pictures [ one.picture ].far &= ~one.parts;

	if ( mark.kind == 4 ) {

		of.far_most = mark.place - 1;

		for ( avc_picture& picture : of.pictures )
			if ( picture.place > of.far_most )
				picture.far = 0;

	}

	if ( mark.kind == 5 )
		avc_forget ( of );

	if ( mark.kind == 6 ) {

		avc_picture& now = of.pictures [ of.current ];

		avc_far_free ( of, mark.place, of.current );
		now.far |= head.parts;
		now.place = mark.place;

	}

}

void films::avc_forget ( avc_decoder& of ) {

	for ( avc_picture& one : of.pictures ) {

		one.near = 0;
		one.far = 0;

	}

	of.far_most = -1;

}

void films::avc_keep ( avc_decoder& of, const avc_head& head ) {

	avc_picture& now = of.pictures [ of.current ];

	if ( head.keep == 0 )
		return;

	of.past.kept_number = head.number;

	if ( head.fresh ) {

		int32_t kept = now.near | now.far | head.parts;

		avc_forget ( of );
		now.near = head.marked ? 0 : kept;
		now.far = head.marked ? kept : 0;
		now.place = 0;
		of.far_most = head.marked ? 0 : -1;

		return;

	}

	avc_wrap ( of, head.number );

	bool cleared = false;

	if ( !head.marked && ( now.near & ~head.parts ) == 0 )
		avc_slide ( of );

	for ( int32_t i = 0; i < head.mark_count; i++ ) {

		cleared = cleared || head.marks [ i ].kind == 5;
		avc_mark_apply ( of, head, head.marks [ i ] );

	}

	if ( ( now.far & head.parts ) == 0 )
		now.near |= head.parts;

	if ( !cleared )
		return;

	int32_t least = now.order ( head.parts );

	now.orders [ 0 ] -= least;
	now.orders [ 1 ] -= least;
	now.number = 0;
	of.past = avc_past { };
	of.past.low = head.parts == AVC_BOTTOM ? 0 : now.orders [ 0 ];

}