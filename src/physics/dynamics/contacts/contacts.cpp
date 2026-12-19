#include "physics/dynamics/contacts/contacts.h"
#include "stock/math/scalar/scalar.h"

float physics::contacts_rate ( const contact_constraint& one, const contact_point_state& point, int32_t row, stock::vector3 velocity_a, stock::vector3 spin_a, stock::vector3 velocity_b, stock::vector3 spin_b ) {

	return stock::dot ( one.directions [ row ], velocity_b - velocity_a ) + stock::dot ( point.turn_b [ row ], spin_b ) - stock::dot ( point.turn_a [ row ], spin_a );

}

void physics::contacts_prepare ( const contact& from, int32_t index, const body& a, const body& b, const stock::list < motion >& motions, softness soft, contact_constraint& out ) {

	const motion& first = motions [ a.motion ];
	const motion& second = motions [ b.motion ];

	out.contact = index;
	out.a = a.motion;
	out.b = b.motion;
	out.directions [ 0 ] = from.found.normal;
	frames_tangents ( out.directions [ 0 ], out.directions [ 1 ], out.directions [ 2 ] );
	out.friction = from.friction;
	out.restitution = from.restitution;
	out.soft = soft;
	out.count = from.found.count;

	for ( int32_t d = 0; d < 3; d++ ) {

		out.push_a [ d ] = bodies_held ( first, first.inverse_mass * out.directions [ d ] );
		out.push_b [ d ] = bodies_held ( second, second.inverse_mass * out.directions [ d ] );

	}

	for ( int32_t k = 0; k < out.count; k++ ) {

		const manifold_point& found = from.found.points [ k ];
		contact_point_state& point = out.points [ k ];

		point.anchor_a = found.point - a.center;
		point.anchor_b = found.point - b.center;
		point.base_separation = found.separation - stock::dot ( point.anchor_b - point.anchor_a, out.directions [ 0 ] );
		point.normal_impulse = found.normal_impulse;
		point.tangent_impulse [ 0 ] = found.tangent_impulse [ 0 ];
		point.tangent_impulse [ 1 ] = found.tangent_impulse [ 1 ];
		point.most_impulse = 0.0f;

		for ( int32_t d = 0; d < 3; d++ ) {

			point.turn_a [ d ] = stock::cross ( point.anchor_a, out.directions [ d ] );
			point.turn_b [ d ] = stock::cross ( point.anchor_b, out.directions [ d ] );
			point.spin_a [ d ] = first.inverse_inertia * point.turn_a [ d ];
			point.spin_b [ d ] = second.inverse_inertia * point.turn_b [ d ];

			float k_row = stock::dot ( out.directions [ d ], out.push_a [ d ] ) + stock::dot ( out.directions [ d ], out.push_b [ d ] ) + stock::dot ( point.turn_a [ d ], point.spin_a [ d ] ) + stock::dot ( point.turn_b [ d ], point.spin_b [ d ] );

			point.masses [ d ] = k_row > 0.0f ? 1.0f / k_row : 0.0f;

		}

		point.relative_velocity = contacts_rate ( out, point, 0, first.velocity, first.angular_velocity, second.velocity, second.angular_velocity );

	}

}

void physics::contacts_warm ( contact_constraint& one, stock::list < motion >& motions ) {

	motion& a = motions [ one.a ];
	motion& b = motions [ one.b ];
	stock::vector3 va = a.velocity;
	stock::vector3 wa = a.angular_velocity;
	stock::vector3 vb = b.velocity;
	stock::vector3 wb = b.angular_velocity;

	for ( int32_t k = 0; k < one.count; k++ ) {

		const contact_point_state& point = one.points [ k ];
		float n = point.normal_impulse;
		float t1 = point.tangent_impulse [ 0 ];
		float t2 = point.tangent_impulse [ 1 ];

		va = va - ( one.push_a [ 0 ] * n + one.push_a [ 1 ] * t1 + one.push_a [ 2 ] * t2 );
		wa = wa - ( point.spin_a [ 0 ] * n + point.spin_a [ 1 ] * t1 + point.spin_a [ 2 ] * t2 );
		vb = vb + ( one.push_b [ 0 ] * n + one.push_b [ 1 ] * t1 + one.push_b [ 2 ] * t2 );
		wb = wb + ( point.spin_b [ 0 ] * n + point.spin_b [ 1 ] * t1 + point.spin_b [ 2 ] * t2 );

	}

	a.velocity = va;
	a.angular_velocity = wa;
	b.velocity = vb;
	b.angular_velocity = wb;

}

void physics::contacts_solve ( contact_constraint& one, stock::list < motion >& motions, float inverse_step, float push_most, bool use_bias ) {

	motion& a = motions [ one.a ];
	motion& b = motions [ one.b ];
	stock::vector3 va = a.velocity;
	stock::vector3 wa = a.angular_velocity;
	stock::vector3 vb = b.velocity;
	stock::vector3 wb = b.angular_velocity;
	stock::vector3 moved = b.delta_position - a.delta_position;
	stock::vector3 normal = one.directions [ 0 ];

	for ( int32_t k = 0; k < one.count; k++ ) {

		contact_point_state& point = one.points [ k ];
		stock::vector3 now_a = stock::rotate ( a.delta_rotation, point.anchor_a );
		stock::vector3 now_b = stock::rotate ( b.delta_rotation, point.anchor_b );
		float separation = stock::dot ( moved + now_b - now_a, normal ) + point.base_separation;
		float bias = 0.0f;
		float mass_scale = 1.0f;
		float impulse_scale = 0.0f;

		if ( separation > 0.0f ) {

			bias = separation * inverse_step;

		} else if ( use_bias ) {

			bias = stock::max ( one.soft.bias_rate * separation, -push_most );
			mass_scale = one.soft.mass_scale;
			impulse_scale = one.soft.impulse_scale;

		}

		float along = contacts_rate ( one, point, 0, va, wa, vb, wb );
		float impulse = -point.masses [ 0 ] * mass_scale * ( along + bias ) - impulse_scale * point.normal_impulse;
		float total = stock::max ( point.normal_impulse + impulse, 0.0f );

		impulse = total - point.normal_impulse;
		point.normal_impulse = total;
		point.most_impulse = stock::max ( point.most_impulse, impulse );
		va = va - one.push_a [ 0 ] * impulse;
		wa = wa - point.spin_a [ 0 ] * impulse;
		vb = vb + one.push_b [ 0 ] * impulse;
		wb = wb + point.spin_b [ 0 ] * impulse;

	}

	for ( int32_t k = 0; k < one.count; k++ ) {

		contact_point_state& point = one.points [ k ];
		float first = point.tangent_impulse [ 0 ] - point.masses [ 1 ] * contacts_rate ( one, point, 1, va, wa, vb, wb );
		float second = point.tangent_impulse [ 1 ] - point.masses [ 2 ] * contacts_rate ( one, point, 2, va, wa, vb, wb );
		float limit = one.friction * point.normal_impulse;
		float size = stock::sqrt ( first * first + second * second );

		if ( size > limit && size > 0.0f ) {

			float scale = limit / size;

			first *= scale;
			second *= scale;

		}

		float change_first = first - point.tangent_impulse [ 0 ];
		float change_second = second - point.tangent_impulse [ 1 ];

		point.tangent_impulse [ 0 ] = first;
		point.tangent_impulse [ 1 ] = second;
		va = va - ( one.push_a [ 1 ] * change_first + one.push_a [ 2 ] * change_second );
		wa = wa - ( point.spin_a [ 1 ] * change_first + point.spin_a [ 2 ] * change_second );
		vb = vb + ( one.push_b [ 1 ] * change_first + one.push_b [ 2 ] * change_second );
		wb = wb + ( point.spin_b [ 1 ] * change_first + point.spin_b [ 2 ] * change_second );

	}

	a.velocity = va;
	a.angular_velocity = wa;
	b.velocity = vb;
	b.angular_velocity = wb;

}

void physics::contacts_bounce ( contact_constraint& one, stock::list < motion >& motions, float threshold ) {

	if ( one.restitution == 0.0f )
		return;

	motion& a = motions [ one.a ];
	motion& b = motions [ one.b ];
	stock::vector3 va = a.velocity;
	stock::vector3 wa = a.angular_velocity;
	stock::vector3 vb = b.velocity;
	stock::vector3 wb = b.angular_velocity;

	for ( int32_t k = 0; k < one.count; k++ ) {

		contact_point_state& point = one.points [ k ];

		if ( point.relative_velocity > -threshold || point.most_impulse == 0.0f )
			continue;

		float along = contacts_rate ( one, point, 0, va, wa, vb, wb );
		float impulse = -point.masses [ 0 ] * ( along + one.restitution * point.relative_velocity );
		float total = stock::max ( point.normal_impulse + impulse, 0.0f );

		impulse = total - point.normal_impulse;
		point.normal_impulse = total;
		point.most_impulse = stock::max ( point.most_impulse, impulse );
		va = va - one.push_a [ 0 ] * impulse;
		wa = wa - point.spin_a [ 0 ] * impulse;
		vb = vb + one.push_b [ 0 ] * impulse;
		wb = wb + point.spin_b [ 0 ] * impulse;

	}

	a.velocity = va;
	a.angular_velocity = wa;
	b.velocity = vb;
	b.angular_velocity = wb;

}

void physics::contacts_store ( const contact_constraint& one, contact& to ) {

	for ( int32_t k = 0; k < one.count && k < to.found.count; k++ ) {

		to.found.points [ k ].normal_impulse = one.points [ k ].normal_impulse;
		to.found.points [ k ].tangent_impulse [ 0 ] = one.points [ k ].tangent_impulse [ 0 ];
		to.found.points [ k ].tangent_impulse [ 1 ] = one.points [ k ].tangent_impulse [ 1 ];
		to.found.points [ k ].most_impulse = one.points [ k ].most_impulse;

	}

}

float physics::contacts_mix_friction ( float a, float b ) {

	return stock::sqrt ( stock::max ( a, 0.0f ) * stock::max ( b, 0.0f ) );

}

float physics::contacts_mix_restitution ( float a, float b ) {

	return stock::max ( a, b );

}