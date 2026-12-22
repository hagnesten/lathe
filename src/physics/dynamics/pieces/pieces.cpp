#include "physics/dynamics/pieces/pieces.h"
#include "stock/math/scalar/scalar.h"

int32_t physics::pieces_count ( const space& in, const body& one ) {

	return one.extras == SPACE_NONE ? 1 : 1 + in.extras [ one.extras ].count ( );

}

const physics::shape& physics::pieces_at ( const space& in, const body& one, int32_t index ) {

	return index == 0 ? one.collider : in.extras [ one.extras ] [ index - 1 ];

}

int64_t physics::pieces_pack ( const piece_part& from ) {

	return ( static_cast < int64_t > ( from.a ) << 48 ) | ( static_cast < int64_t > ( from.b ) << 32 ) | static_cast < int64_t > ( from.face + 1 );

}

physics::piece_part physics::pieces_unpack ( int64_t part ) {

	piece_part made;

	if ( part == SPACE_NONE )
		return made;

	made.a = static_cast < int32_t > ( part >> 48 );
	made.b = static_cast < int32_t > ( part >> 32 ) & PIECES_MOST;
	made.face = static_cast < int32_t > ( part & 0x7FFFFFFF ) - 1;

	return made;

}

bool physics::pieces_hold ( const space& in, const contact& touch ) {

	piece_part part = pieces_unpack ( touch.part );

	return touch.part >= SPACE_NONE && part.a < pieces_count ( in, in.bodies [ touch.a ] ) && part.b < pieces_count ( in, in.bodies [ touch.b ] );

}

void physics::pieces_keep ( space& in, body& one, const stock::list < shape >& extras, int32_t old ) {

	one.extras = old;

	if ( extras.empty ( ) || !one.has_shape ) {

		pieces_drop ( in, one );

		return;

	}

	if ( old == SPACE_NONE && !in.free_extras.empty ( ) ) {

		one.extras = in.free_extras.back ( );
		in.free_extras.pop ( );

	} else if ( old == SPACE_NONE ) {

		in.extras.emplace ( );
		one.extras = in.extras.count ( ) - 1;

	}

	in.extras [ one.extras ] = extras;
	in.extras [ one.extras ].cut ( PIECES_MOST );

}

void physics::pieces_drop ( space& in, body& one ) {

	if ( one.extras == SPACE_NONE )
		return;

	in.extras [ one.extras ].clear ( );
	in.free_extras.push ( one.extras );
	one.extras = SPACE_NONE;

}

void physics::pieces_weigh ( const space& in, body& one, float given_mass ) {

	bodies_mass ( one, space_hull_of ( in, one.collider ), given_mass );

	if ( one.extras == SPACE_NONE )
		return;

	mass_facts whole = shapes_mass ( one.collider, space_hull_of ( in, one.collider ) );

	for ( const shape& form : in.extras [ one.extras ] )
		whole = shapes_mass_join ( whole, shapes_mass ( form, space_hull_of ( in, form ) ) );

	bodies_weigh ( one, whole, given_mass );
	one.reach = 0.0f;

	for ( int32_t i = 0; i < pieces_count ( in, one ); i++ ) {

		const shape& form = pieces_at ( in, one, i );

		one.reach = stock::max ( one.reach, shapes_reach ( form, space_hull_of ( in, form ), one.local_center ) );

	}

}

physics::bounds physics::pieces_bounds ( const space& in, const body& one ) {

	bounds made = shapes_bounds ( one.collider, space_hull_of ( in, one.collider ), one.place );

	for ( int32_t i = 1; i < pieces_count ( in, one ); i++ ) {

		const shape& form = pieces_at ( in, one, i );

		made = bounds_join ( made, shapes_bounds ( form, space_hull_of ( in, form ), one.place ) );

	}

	return made;

}