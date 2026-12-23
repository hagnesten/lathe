#include "physics/dynamics/surfaces/surfaces.h"
#include "physics/dynamics/lanes/lanes.h"
#include "physics/dynamics/pieces/pieces.h"
#include "stock/math/scalar/scalar.h"

bool physics::surfaces_run ( const shape& one ) {

	return stock::length_squared ( one.skin.run ) > 0.0f || stock::length_squared ( one.skin.turn ) > 0.0f;

}

bool physics::surfaces_one_way ( const shape& one ) {

	return stock::length_squared ( one.skin.open ) > 0.0f;

}

stock::vector3 physics::surfaces_rate ( const body& one, const shape& form, stock::vector3 arm, float step ) {

	stock::vector3 turn = pose_vector ( one.place, form.skin.turn );
	stock::vector3 rate = pose_vector ( one.place, form.skin.run ) + stock::cross ( turn, arm );

	return rate + stock::cross ( turn, rate ) * ( step * 0.5f );

}

void physics::surfaces_under ( const pose& place, shape& one ) {

	one.skin.turn = pose_vector ( place, one.skin.turn );
	one.skin.run = pose_vector ( place, one.skin.run ) - stock::cross ( one.skin.turn, place.position );
	one.skin.open = pose_vector ( place, one.skin.open );

}

bool physics::surfaces_block ( const body& one, const shape& form, stock::vector3 normal, stock::vector3 way ) {

	if ( !surfaces_one_way ( form ) )
		return true;

	stock::vector3 open = pose_vector ( one.place, form.skin.open );

	return stock::dot ( open, normal ) >= form.skin.lean && stock::dot ( open, way ) <= SURFACES_RISING;

}

bool physics::surfaces_meet ( const body& one, const shape& form, one_way_rule rule, const ray_hit& hit, stock::vector3 way ) {

	return rule == one_way_rule::SOLID || !surfaces_one_way ( form ) || ( rule == one_way_rule::OBEY && hit.fraction > 0.0f && surfaces_block ( one, form, hit.normal, way ) );

}

bool physics::surfaces_driven ( const space& in, const contact& touch ) {

	piece_part part = pieces_unpack ( touch.part );

	return surfaces_run ( pieces_at ( in, in.bodies [ touch.a ], part.a ) ) || surfaces_run ( pieces_at ( in, in.bodies [ touch.b ], part.b ) );

}

stock::vector3 physics::surfaces_slip ( const space& in, const contact& touch, stock::vector3 point ) {

	piece_part part = pieces_unpack ( touch.part );
	const body& a = in.bodies [ touch.a ];
	const body& b = in.bodies [ touch.b ];

	return surfaces_rate ( b, pieces_at ( in, b, part.b ), point - bodies_pose ( b, touch.block ).position, in.room.step ) - surfaces_rate ( a, pieces_at ( in, a, part.a ), point - bodies_pose ( a, touch.block ).position, in.room.step );

}

void physics::surfaces_lanes ( const space& in, contact_lanes& one ) {

	for ( int32_t lane = 0; lane < WIDE_LANES && one.contacts [ lane ] >= 0; lane++ ) {

		const contact& touch = in.contacts [ one.contacts [ lane ] ];
		stock::vector3 directions [ 3 ];

		if ( !touch.driven )
			continue;

		lanes_directions ( touch, in.bodies [ touch.a ], in.bodies [ touch.b ], directions );

		for ( int32_t k = 0; k < touch.found.count; k++ ) {

			stock::vector3 slip = surfaces_slip ( in, touch, touch.found.points [ k ].point );

			one.points [ k ].drive [ 0 ] [ lane ] = stock::dot ( slip, directions [ 1 ] );
			one.points [ k ].drive [ 1 ] [ lane ] = stock::dot ( slip, directions [ 2 ] );

		}

	}

}

bool physics::surfaces_pass ( const space& in, const contact& touch, bool held ) {

	piece_part part = pieces_unpack ( touch.part );
	const body& a = in.bodies [ touch.a ];
	const body& b = in.bodies [ touch.b ];
	const shape& first = pieces_at ( in, a, part.a );
	const shape& second = pieces_at ( in, b, part.b );

	if ( ( !surfaces_one_way ( first ) && !surfaces_one_way ( second ) ) || touch.found.count == 0 )
		return false;

	int32_t deepest = 0;
	stock::vector3 way;

	for ( int32_t k = 1; k < touch.found.count; k++ )
		if ( touch.found.points [ k ].separation < touch.found.points [ deepest ].separation )
			deepest = k;

	if ( !held ) {

		const manifold_point& point = touch.found.points [ deepest ];

		way = b.velocity + stock::cross ( b.angular_velocity, point.point - bodies_center ( b, touch.block ) ) - a.velocity - stock::cross ( a.angular_velocity, point.point - bodies_center ( a, touch.block ) );

		if ( point.separation - stock::dot ( way, touch.found.normal ) * in.room.step < -SURFACES_DEEP )
			return true;

	}

	return !surfaces_block ( a, first, touch.found.normal, way ) || !surfaces_block ( b, second, -touch.found.normal, -way );

}

void physics::surfaces_wake ( space& in ) {

	for ( const contact& touch : in.contacts ) {

		if ( !touch.touching || touch.sensor || !( in.bodies [ touch.a ].sleeping || in.bodies [ touch.b ].sleeping ) )
			continue;

		if ( !surfaces_driven ( in, touch ) )
			continue;

		space_wake ( in, touch.a );
		space_wake ( in, touch.b );

	}

}