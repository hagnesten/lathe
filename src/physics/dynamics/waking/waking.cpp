#include "physics/dynamics/waking/waking.h"
#include "physics/dynamics/touching/touching.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"

bool physics::waking_rests ( const body& one ) {

	return one.kind == body_kind::DYNAMIC && one.sleeping;

}

float physics::waking_gap ( space& in, const body& a, const body& b ) {

	step_hand& hand = in.room.hands [ 0 ];
	float gap = in.settings.speculative;

	touching_parts_of ( in, a, b, hand );

	for ( int64_t part : hand.parts ) {

		manifold found;

		touching_shapes ( in, a, b, touching_block ( a, b ), part, hand.clip, found );

		for ( int32_t k = 0; k < found.count; k++ )
			gap = stock::min ( gap, found.points [ k ].separation );

	}

	return gap;

}

int32_t physics::waking_gap_before ( const space& in, int32_t first, float& gap ) {

	const contact& start = in.contacts [ first ];
	int32_t end = first;

	gap = in.settings.speculative;

	for ( ; end < in.contacts.count ( ) && in.contacts [ end ].key_a == start.key_a && in.contacts [ end ].key_b == start.key_b; end++ )
		for ( int32_t k = 0; k < in.contacts [ end ].found.count; k++ )
			gap = stock::min ( gap, in.contacts [ end ].found.points [ k ].separation );

	return end;

}

void physics::waking_moved ( space& in ) {

	stock::list < uint8_t >& marks = in.room.marks;

	in.room.watched.clear ( );

	if ( in.placed.empty ( ) )
		return;

	marks.fill ( in.bodies.count ( ), 0 );

	for ( int32_t i : in.placed )
		marks [ i ] = WAKING_PLACED;

	for ( int32_t i = 0; i < in.contacts.count ( ); ) {

		const contact& touch = in.contacts [ i ];
		const body& a = in.bodies [ touch.a ];
		const body& b = in.bodies [ touch.b ];
		float before = 0.0f;
		bool asked = ( ( marks [ touch.a ] | marks [ touch.b ] ) & WAKING_PLACED ) != 0 && !touching_looks ( a ) && !touching_looks ( b ) && a.has_shape && b.has_shape;

		marks [ touch.a ] |= WAKING_KNOWN;
		marks [ touch.b ] |= WAKING_KNOWN;
		i = waking_gap_before ( in, i, before );

		if ( !asked || ( touching_allowed ( in, touch.a, touch.b ) && stock::abs ( waking_gap ( in, a, b ) - before ) <= WAKING_MOVED ) )
			continue;

		if ( touch.sensor ) {

			if ( a.key == touch.key_a && b.key == touch.key_b )
				waking_watch ( in, touch.a, touch.b );

			continue;

		}

		marks [ touch.a ] |= WAKING_WAKE;
		marks [ touch.b ] |= WAKING_WAKE;

	}

	for ( int32_t i : in.placed )
		waking_near ( in, i );

	for ( int32_t i = 0; i < marks.count ( ); i++ )
		if ( marks [ i ] & WAKING_WAKE )
			space_wake ( in, i );

	in.placed.clear ( );

}

void physics::waking_near ( space& in, int32_t index ) {

	const body& one = in.bodies [ index ];
	stock::list < int32_t > found;

	if ( !one.alive || !one.has_shape || touching_looks ( one ) )
		return;

	tree_query ( space_tree ( in, one.frame ), one.box, found );

	for ( int32_t j : found ) {

		const body& other = in.bodies [ j ];
		bool sensor = one.collider.sensor || other.collider.sensor;

		if ( j == index || touching_looks ( other ) || !( waking_rests ( one ) || waking_rests ( other ) ) || !bounds_overlap ( one.box, other.box ) || !touching_allowed ( in, index, j ) )
			continue;

		uint64_t key_a = stock::min ( one.key, other.key );
		uint64_t key_b = stock::max ( one.key, other.key );
		int32_t at = stock::count_below ( in.contacts, [ & ] ( const contact& touch ) {

			return space_pair_before ( touch.key_a, touch.key_b, key_a, key_b );

		} );

		if ( at < in.contacts.count ( ) && in.contacts [ at ].key_a == key_a && in.contacts [ at ].key_b == key_b )
			continue;

		if ( waking_gap ( in, one.key < other.key ? one : other, one.key < other.key ? other : one ) >= in.settings.speculative - WAKING_MOVED )
			continue;

		if ( sensor ) {

			if ( index < j || !( in.room.marks [ j ] & WAKING_PLACED ) )
				waking_watch ( in, index, j );

			continue;

		}

		if ( waking_rests ( one ) && ( in.room.marks [ index ] & WAKING_KNOWN ) )
			in.room.marks [ index ] |= WAKING_WAKE;

		if ( waking_rests ( other ) && ( in.room.marks [ j ] & WAKING_KNOWN ) )
			in.room.marks [ j ] |= WAKING_WAKE;

	}

}

void physics::waking_watch ( space& in, int32_t a, int32_t b ) {

	if ( touching_allowed ( in, a, b ) )
		in.room.watched.push ( in.ranks [ a ] < in.ranks [ b ] ? body_pair { a, b } : body_pair { b, a } );

}

void physics::waking_unsettled ( space& in ) {

	for ( int32_t i = 0; i < in.contacts.count ( ); ) {

		const contact& touch = in.contacts [ i ];
		const body& a = in.bodies [ touch.a ];
		const body& b = in.bodies [ touch.b ];
		int32_t root = space_island_root ( in, a.kind == body_kind::DYNAMIC ? touch.a : touch.b );
		bool asked = !touch.sensor && ( touching_looks ( a ) || touching_looks ( b ) ) && in.room.island_rest [ root ] >= in.settings.sleep_after && in.room.island_rest [ root ] < FRAMES_HUGE;
		float before = 0.0f;

		i = waking_gap_before ( in, i, before );

		if ( asked && stock::abs ( waking_gap ( in, a, b ) - before ) > WAKING_SETTLED )
			in.room.island_rest [ root ] = 0.0f;

	}

}