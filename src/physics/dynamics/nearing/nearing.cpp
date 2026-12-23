#include "physics/dynamics/nearing/nearing.h"
#include "stock/math/scalar/scalar.h"

void physics::nearing_stray ( space& in, int32_t index ) {

	if ( in.strayed.count ( ) <= in.bodies.count ( ) )
		in.strayed.push ( index );
	else
		in.room.near_known = false;

}

void physics::nearing_follow ( space& in, jobs::pool* workers ) {

	step_room& room = in.room;
	int32_t used = 0;

	if ( !room.near_known ) {

		in.strayed.clear ( );

		for ( stock::list < int32_t >& near : room.near )
			near.clear ( );

		for ( int32_t i = 0; i < in.bodies.count ( ); i++ )
			in.strayed.push ( i );

	}

	if ( in.strayed.empty ( ) )
		return;

	while ( room.near.count ( ) < in.bodies.count ( ) )
		room.near.emplace ( );

	room.marks.fill ( in.bodies.count ( ), 0 );

	for ( int32_t i : in.strayed ) {

		if ( room.marks [ i ] )
			continue;

		room.marks [ i ] = 1;
		in.strayed [ used++ ] = i;

	}

	in.strayed.cut ( used );
	nearing_forget ( in );
	room.near_known = true;

	for ( step_hand& hand : room.hands )
		hand.near.clear ( );

	jobs::gang_clear ( room.gang );
	jobs::gang_add ( room.gang, used, NEARING_BODIES );
	jobs::gang_run ( room.gang, workers, [ & ] ( int32_t, int32_t block, int32_t who ) {

		int32_t end = stock::min ( ( block + 1 ) * NEARING_BODIES, used );

		for ( int32_t i = block * NEARING_BODIES; i < end; i++ )
			nearing_look ( in, in.strayed [ i ], room.hands [ who ] );

	} );

	for ( const step_hand& hand : room.hands ) {

		for ( const near_pair& pair : hand.near ) {

			if ( in.bodies [ pair.a ].kind != body_kind::STATIC )
				room.near [ pair.a ].push ( pair.b );

			if ( in.bodies [ pair.b ].kind != body_kind::STATIC )
				room.near [ pair.b ].push ( pair.a );

		}

	}

	in.strayed.clear ( );

}

void physics::nearing_forget ( space& in ) {

	step_room& room = in.room;
	bool whole = in.strayed.count ( ) * NEARING_SHARE >= in.bodies.count ( );

	for ( int32_t i = 0; !whole && i < in.strayed.count ( ); i++ )
		whole = in.bodies [ in.strayed [ i ] ].kind == body_kind::STATIC;

	for ( int32_t i = 0; whole && i < in.bodies.count ( ); i++ )
		for ( int32_t n = room.near [ i ].count ( ) - 1; n >= 0; n-- )
			if ( room.marks [ room.near [ i ] [ n ] ] )
				room.near [ i ].remove_fast ( n );

	for ( int32_t i : in.strayed ) {

		for ( int32_t other : room.near [ i ] ) {

			int32_t at = room.near [ other ].find ( i );

			if ( at >= 0 )
				room.near [ other ].remove_fast ( at );

		}

		room.near [ i ].clear ( );

	}

}

void physics::nearing_look ( const space& in, int32_t index, step_hand& hand ) {

	const body& one = in.bodies [ index ];

	if ( !one.alive || one.proxy == TREE_ABSENT )
		return;

	const tree& broad = space_tree ( in, one.frame );

	hand.found.clear ( );
	tree_query ( broad, broad.nodes [ one.proxy ].box, hand.found );

	for ( int32_t other : hand.found )
		if ( other != index && !( in.room.marks [ other ] && other < index ) && ( one.kind != body_kind::STATIC || in.bodies [ other ].kind != body_kind::STATIC ) )
			hand.near.push ( near_pair { index, other } );

}