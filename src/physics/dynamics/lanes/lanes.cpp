#include "physics/dynamics/lanes/lanes.h"
#include "stock/essentials/basics/basics.h"

void physics::lanes_prepare ( const stock::list < contact >& contacts, const stock::list < body >& bodies, const stock::list < motion >& motions, const lane_softness& soft, contact_lanes& one ) {

	stock::wide_vector3 inertia_a [ 3 ];
	stock::wide_vector3 inertia_b [ 3 ];

	one.count = 0;
	one.bounces = false;
	one.driven = false;

	for ( int32_t lane = 0; lane < WIDE_LANES && one.contacts [ lane ] >= 0; lane++ ) {

		const contact& from = contacts [ one.contacts [ lane ] ];
		const body& a = bodies [ from.a ];
		const body& b = bodies [ from.b ];
		stock::vector3 directions [ 3 ];

		lanes_directions ( from, a, b, directions );

		for ( int32_t d = 0; d < 3; d++ )
			stock::wide_set ( one.directions [ d ], lane, directions [ d ] );

		one.a.motions [ lane ] = a.motion;
		one.b.motions [ lane ] = b.motion;
		lanes_body ( motions [ a.motion ], one, lane, one.a, inertia_a );
		lanes_body ( motions [ b.motion ], one, lane, one.b, inertia_b );

		const softness& held = one.a.moves [ lane ] && one.b.moves [ lane ] ? soft.loose : soft.firm;

		one.friction [ lane ] = from.friction;
		one.restitution [ lane ] = from.restitution;
		one.bias_rate [ lane ] = held.bias_rate;
		one.mass_scale [ lane ] = held.mass_scale;
		one.impulse_scale [ lane ] = held.impulse_scale;
		one.count = stock::max ( one.count, from.found.count );
		one.bounces = one.bounces || from.restitution != 0.0f;
		one.driven = one.driven || from.driven;

		for ( int32_t k = 0; k < from.found.count; k++ ) {

			const manifold_point& found = from.found.points [ k ];
			lane_point& point = one.points [ k ];
			stock::vector3 anchor_a = found.point - bodies_center ( a, from.block );
			stock::vector3 anchor_b = found.point - bodies_center ( b, from.block );

			stock::wide_set ( point.a.anchor, lane, anchor_a );
			stock::wide_set ( point.b.anchor, lane, anchor_b );
			point.separation [ lane ] = found.separation - stock::dot ( anchor_b - anchor_a, directions [ 0 ] );
			point.impulses [ 0 ] [ lane ] = found.normal_impulse;
			point.impulses [ 1 ] [ lane ] = found.tangent_impulse [ 0 ];
			point.impulses [ 2 ] [ lane ] = found.tangent_impulse [ 1 ];
			point.masses [ 0 ] [ lane ] = 1.0f;

		}

	}

	lane_motion a = lanes_motion ( motions, one.a );
	lane_motion b = lanes_motion ( motions, one.b );
	stock::wide_float none = { };
	stock::wide_float whole = stock::wide_all ( 1.0f );
	stock::wide_float used_count = none;
	stock::wide_vector3 whole_turn_a;
	stock::wide_vector3 whole_turn_b;

	for ( int32_t k = 0; k < one.count; k++ )
		used_count += one.points [ k ].masses [ 0 ];

	one.share = stock::wide_pick ( used_count > none, whole / used_count, none );

	for ( int32_t k = 0; k < one.count; k++ ) {

		lane_point& point = one.points [ k ];
		stock::wide_float part = point.masses [ 0 ] * one.share;
		stock::wide_mask used = point.masses [ 0 ] > none;

		lanes_arm ( inertia_a, one.directions, point.a );
		lanes_arm ( inertia_b, one.directions, point.b );
		point.approach = stock::dot ( one.directions [ 0 ], lanes_rate ( point, a, b ) );
		one.whole_spin_a = one.whole_spin_a + point.a.spin [ 0 ] * part;
		one.whole_spin_b = one.whole_spin_b + point.b.spin [ 0 ] * part;
		whole_turn_a = whole_turn_a + stock::cross ( point.a.anchor, one.directions [ 0 ] ) * part;
		whole_turn_b = whole_turn_b + stock::cross ( point.b.anchor, one.directions [ 0 ] ) * part;

		stock::wide_float held [ 3 ];

		for ( int32_t d = 0; d < 3; d++ )
			held [ d ] = stock::dot ( one.directions [ d ], one.a.push [ d ] + one.b.push [ d ] ) + stock::dot ( stock::cross ( point.a.anchor, one.directions [ d ] ), point.a.spin [ d ] ) + stock::dot ( stock::cross ( point.b.anchor, one.directions [ d ] ), point.b.spin [ d ] );

		stock::wide_float least = stock::wide_max ( stock::wide_max ( held [ 0 ], held [ 1 ] ), held [ 2 ] ) * stock::wide_all ( LANES_STUCK );

		for ( int32_t d = 0; d < 3; d++ )
			point.masses [ d ] = stock::wide_pick ( used & ( held [ d ] > least ), whole / held [ d ], none );

	}

	stock::wide_float held = stock::dot ( one.directions [ 0 ], one.a.push [ 0 ] + one.b.push [ 0 ] ) + stock::dot ( whole_turn_a, one.whole_spin_a ) + stock::dot ( whole_turn_b, one.whole_spin_b );

	one.whole_mass = stock::wide_pick ( held > none, whole / held, none );

}

void physics::lanes_directions ( const contact& of, const body& a, const body& b, stock::vector3* out ) {

	stock::vector3 across = stock::cross ( bodies_stuck ( a, b ), of.found.normal );
	float size = stock::length ( across );

	out [ 0 ] = of.found.normal;

	if ( size < LANES_ALONG ) {

		frames_tangents ( out [ 0 ], out [ 1 ], out [ 2 ] );

		return;

	}

	out [ 1 ] = across / size;
	out [ 2 ] = stock::cross ( out [ 0 ], out [ 1 ] );

}

void physics::lanes_body ( const motion& from, const contact_lanes& one, int32_t lane, lane_body& out, stock::wide_vector3* inertia ) {

	out.moves [ lane ] = from.moves;

	for ( int32_t d = 0; d < 3; d++ ) {

		stock::vector3 way = { one.directions [ d ].x [ lane ], one.directions [ d ].y [ lane ], one.directions [ d ].z [ lane ] };

		stock::wide_set ( out.push [ d ], lane, bodies_held ( from, from.inverse_mass * way ) );
		stock::wide_set ( inertia [ d ], lane, from.inverse_inertia.columns [ d ] );

	}

}

void physics::lanes_arm ( const stock::wide_vector3* inertia, const stock::wide_vector3* directions, lane_arm& arm ) {

	for ( int32_t d = 0; d < 3; d++ ) {

		stock::wide_vector3 turn = stock::cross ( arm.anchor, directions [ d ] );

		arm.spin [ d ] = inertia [ 0 ] * turn.x + inertia [ 1 ] * turn.y + inertia [ 2 ] * turn.z;

	}

}

physics::lane_motion physics::lanes_motion ( const stock::list < motion >& motions, const lane_body& of ) {

	stock::wide_float rows [ 2 ] [ WIDE_LANES ];

	for ( int32_t lane = 0; lane < WIDE_LANES; lane++ ) {

		const motion& from = motions [ of.motions [ lane ] ];

		rows [ 0 ] [ lane ] = stock::wide_load ( &from.velocity.x );
		rows [ 1 ] [ lane ] = stock::wide_load ( &from.angular_velocity.x );

	}

	for ( stock::wide_float* row : rows )
		stock::wide_turn ( row [ 0 ], row [ 1 ], row [ 2 ], row [ 3 ] );

	return { { rows [ 0 ] [ 0 ], rows [ 0 ] [ 1 ], rows [ 0 ] [ 2 ] }, rows [ 0 ] [ 3 ], { rows [ 1 ] [ 0 ], rows [ 1 ] [ 1 ], rows [ 1 ] [ 2 ] }, rows [ 1 ] [ 3 ] };

}

physics::lane_moved physics::lanes_moved ( const stock::list < motion >& motions, const lane_body& of ) {

	stock::wide_float rows [ 2 ] [ WIDE_LANES ];

	for ( int32_t lane = 0; lane < WIDE_LANES; lane++ ) {

		const motion& from = motions [ of.motions [ lane ] ];

		rows [ 0 ] [ lane ] = stock::wide_load ( &from.delta_position.x );
		rows [ 1 ] [ lane ] = stock::wide_load ( &from.delta_rotation.x );

	}

	for ( stock::wide_float* row : rows )
		stock::wide_turn ( row [ 0 ], row [ 1 ], row [ 2 ], row [ 3 ] );

	return { { rows [ 0 ] [ 0 ], rows [ 0 ] [ 1 ], rows [ 0 ] [ 2 ] }, { rows [ 1 ] [ 0 ], rows [ 1 ] [ 1 ], rows [ 1 ] [ 2 ] }, rows [ 1 ] [ 3 ] };

}

void physics::lanes_keep ( stock::list < motion >& motions, const lane_body& of, lane_motion now ) {

	stock::wide_float linear [ WIDE_LANES ] = { now.velocity.x, now.velocity.y, now.velocity.z, now.linear_keep };
	stock::wide_float angular [ WIDE_LANES ] = { now.spin.x, now.spin.y, now.spin.z, now.angular_keep };

	stock::wide_turn ( linear [ 0 ], linear [ 1 ], linear [ 2 ], linear [ 3 ] );
	stock::wide_turn ( angular [ 0 ], angular [ 1 ], angular [ 2 ], angular [ 3 ] );

	for ( int32_t lane = 0; lane < WIDE_LANES; lane++ ) {

		if ( !of.moves [ lane ] )
			continue;

		motion& to = motions [ of.motions [ lane ] ];

		stock::wide_store ( &to.velocity.x, linear [ lane ] );
		stock::wide_store ( &to.angular_velocity.x, angular [ lane ] );

	}

}

stock::wide_vector3 physics::lanes_turned_back ( const lane_moved& by, const stock::wide_vector3& way ) {

	stock::wide_vector3 twice = stock::cross ( way, by.turn ) * stock::wide_all ( 2.0f );

	return way + twice * by.turn_w + stock::cross ( twice, by.turn );

}

stock::wide_vector3 physics::lanes_rate ( const lane_point& point, const lane_motion& a, const lane_motion& b ) {

	return b.velocity + stock::cross ( b.spin, point.b.anchor ) - a.velocity - stock::cross ( a.spin, point.a.anchor );

}

void physics::lanes_push ( const contact_lanes& one, const lane_point& point, int32_t row, stock::wide_float impulse, lane_motion& a, lane_motion& b ) {

	a.velocity = a.velocity - one.a.push [ row ] * impulse;
	a.spin = a.spin - point.a.spin [ row ] * impulse;
	b.velocity = b.velocity + one.b.push [ row ] * impulse;
	b.spin = b.spin + point.b.spin [ row ] * impulse;

}

stock::wide_float physics::lanes_bias ( const contact_lanes& one, stock::wide_float separation, float inverse_step, float push_most, bool use_bias ) {

	stock::wide_float none = { };
	stock::wide_float closing = use_bias ? stock::wide_max ( one.bias_rate * separation, stock::wide_all ( -push_most ) ) : none;

	return stock::wide_pick ( separation > none, separation * stock::wide_all ( inverse_step ), closing );

}

void physics::lanes_solve_whole ( contact_lanes& one, const stock::wide_float* biases, bool use_bias, lane_motion& a, lane_motion& b ) {

	stock::wide_float none = { };
	stock::wide_float wanted = none;
	stock::wide_float held = none;
	stock::wide_float least = stock::wide_all ( FRAMES_HUGE );

	for ( int32_t k = 0; k < one.count; k++ ) {

		const lane_point& point = one.points [ k ];
		stock::wide_mask used = point.masses [ 0 ] > none;

		wanted += stock::wide_pick ( used, stock::dot ( one.directions [ 0 ], lanes_rate ( point, a, b ) ) + biases [ k ], none );
		held += point.impulses [ 0 ];
		least = stock::wide_pick ( used & ( point.impulses [ 0 ] < least ), point.impulses [ 0 ], least );

	}

	stock::wide_float whole = -one.whole_mass * wanted * one.share;

	if ( use_bias )
		whole = whole * one.mass_scale - one.impulse_scale * held;

	stock::wide_float each = stock::wide_max ( whole * one.share, -least );

	whole = stock::wide_pick ( one.share > none, each / one.share, none );

	for ( int32_t k = 0; k < one.count; k++ )
		one.points [ k ].impulses [ 0 ] += stock::wide_pick ( one.points [ k ].masses [ 0 ] > none, each, none );

	a.velocity = a.velocity - one.a.push [ 0 ] * whole;
	a.spin = a.spin - one.whole_spin_a * whole;
	b.velocity = b.velocity + one.b.push [ 0 ] * whole;
	b.spin = b.spin + one.whole_spin_b * whole;

}

void physics::lanes_warm ( contact_lanes& one, stock::list < motion >& motions ) {

	lane_motion a = lanes_motion ( motions, one.a );
	lane_motion b = lanes_motion ( motions, one.b );

	for ( int32_t k = 0; k < one.count; k++ )
		for ( int32_t d = 0; d < 3; d++ )
			lanes_push ( one, one.points [ k ], d, one.points [ k ].impulses [ d ], a, b );

	lanes_keep ( motions, one.a, a );
	lanes_keep ( motions, one.b, b );

}

void physics::lanes_solve ( contact_lanes& one, stock::list < motion >& motions, float inverse_step, float push_most, bool use_bias ) {

	lane_motion a = lanes_motion ( motions, one.a );
	lane_motion b = lanes_motion ( motions, one.b );
	lane_moved moved_a = lanes_moved ( motions, one.a );
	lane_moved moved_b = lanes_moved ( motions, one.b );
	const stock::wide_vector3& normal = one.directions [ 0 ];
	stock::wide_vector3 normal_a = lanes_turned_back ( moved_a, normal );
	stock::wide_vector3 normal_b = lanes_turned_back ( moved_b, normal );
	stock::wide_float apart = stock::dot ( moved_b.distance - moved_a.distance, normal );
	stock::wide_float none = { };
	stock::wide_float whole = stock::wide_all ( 1.0f );
	stock::wide_float separations [ MANIFOLDS_POINTS_MOST ];
	stock::wide_float biases [ MANIFOLDS_POINTS_MOST ];

	for ( int32_t k = 0; k < one.count; k++ ) {

		const lane_point& point = one.points [ k ];

		separations [ k ] = apart + stock::dot ( point.b.anchor, normal_b ) - stock::dot ( point.a.anchor, normal_a ) + point.separation;
		biases [ k ] = lanes_bias ( one, separations [ k ], inverse_step, push_most, use_bias );

	}

	if ( one.count > 1 )
		lanes_solve_whole ( one, biases, use_bias, a, b );

	for ( int32_t k = 0; k < one.count; k++ ) {

		lane_point& point = one.points [ k ];
		stock::wide_mask soft = separations [ k ] <= none;
		stock::wide_float mass = point.masses [ 0 ] * stock::wide_pick ( soft, use_bias ? one.mass_scale : whole, whole );
		stock::wide_float kept = whole - stock::wide_pick ( soft, use_bias ? one.impulse_scale : none, none );
		stock::wide_float along = stock::dot ( normal, lanes_rate ( point, a, b ) );
		stock::wide_float total = stock::wide_max ( point.impulses [ 0 ] * kept - mass * ( along + biases [ k ] ), none );
		stock::wide_float impulse = total - point.impulses [ 0 ];

		point.impulses [ 0 ] = total;
		point.most_impulse = stock::wide_max ( point.most_impulse, total );
		lanes_push ( one, point, 0, impulse, a, b );

	}

	for ( int32_t k = 0; k < one.count; k++ ) {

		lane_point& point = one.points [ k ];
		stock::wide_vector3 sliding = lanes_rate ( point, a, b );
		stock::wide_float first = point.impulses [ 1 ] - point.masses [ 1 ] * stock::dot ( one.directions [ 1 ], sliding );
		stock::wide_float second = point.impulses [ 2 ] - point.masses [ 2 ] * stock::dot ( one.directions [ 2 ], sliding );

		if ( one.driven ) {

			first -= point.masses [ 1 ] * point.drive [ 0 ];
			second -= point.masses [ 2 ] * point.drive [ 1 ];

		}

		stock::wide_float limit = one.friction * point.impulses [ 0 ];
		stock::wide_float size = stock::wide_sqrt ( first * first + second * second );
		stock::wide_float scale = stock::wide_pick ( size > limit, limit / size, whole );

		first *= scale;
		second *= scale;
		lanes_push ( one, point, 1, first - point.impulses [ 1 ], a, b );
		lanes_push ( one, point, 2, second - point.impulses [ 2 ], a, b );
		point.impulses [ 1 ] = first;
		point.impulses [ 2 ] = second;

	}

	lanes_keep ( motions, one.a, a );
	lanes_keep ( motions, one.b, b );

}

void physics::lanes_bounce ( contact_lanes& one, stock::list < motion >& motions, float threshold ) {

	if ( !one.bounces )
		return;

	lane_motion a = lanes_motion ( motions, one.a );
	lane_motion b = lanes_motion ( motions, one.b );
	stock::wide_float none = { };

	for ( int32_t k = 0; k < one.count; k++ ) {

		lane_point& point = one.points [ k ];
		stock::wide_mask bounced = ( point.approach <= stock::wide_all ( -threshold ) ) & ( point.most_impulse > none ) & ( one.restitution > none );
		stock::wide_float along = stock::dot ( one.directions [ 0 ], lanes_rate ( point, a, b ) );
		stock::wide_float wanted = stock::wide_max ( point.impulses [ 0 ] - point.masses [ 0 ] * ( along + one.restitution * point.approach ), none );
		stock::wide_float total = stock::wide_pick ( bounced, wanted, point.impulses [ 0 ] );
		stock::wide_float impulse = total - point.impulses [ 0 ];

		point.impulses [ 0 ] = total;
		point.most_impulse = stock::wide_max ( point.most_impulse, total );
		lanes_push ( one, point, 0, impulse, a, b );

	}

	lanes_keep ( motions, one.a, a );
	lanes_keep ( motions, one.b, b );

}

void physics::lanes_store ( const contact_lanes& one, stock::list < contact >& contacts ) {

	for ( int32_t lane = 0; lane < WIDE_LANES && one.contacts [ lane ] >= 0; lane++ ) {

		manifold& found = contacts [ one.contacts [ lane ] ].found;

		for ( int32_t k = 0; k < found.count; k++ ) {

			const lane_point& from = one.points [ k ];
			manifold_point& to = found.points [ k ];

			to.normal_impulse = from.impulses [ 0 ] [ lane ];
			to.tangent_impulse [ 0 ] = from.impulses [ 1 ] [ lane ];
			to.tangent_impulse [ 1 ] = from.impulses [ 2 ] [ lane ];
			to.most_impulse = from.most_impulse [ lane ];

		}

	}

}