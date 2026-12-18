#include "physics/dynamics/contacts/contacts.h"
#include "stock/math/scalar/scalar.h"

float physics::contacts_effective ( const motion& a, const motion& b, stock::vector3 offset_a, stock::vector3 offset_b, stock::vector3 direction ) {

	stock::vector3 turn_a = stock::cross ( offset_a, direction );
	stock::vector3 turn_b = stock::cross ( offset_b, direction );
	float k = stock::dot ( direction, a.inverse_mass * direction ) + stock::dot ( direction, b.inverse_mass * direction ) + stock::dot ( turn_a, a.inverse_inertia * turn_a ) + stock::dot ( turn_b, b.inverse_inertia * turn_b );

	return k > 0.0f ? 1.0f / k : 0.0f;

}

void physics::contacts_prepare ( const contact& from, int32_t index, const body& a, const body& b, const stock::list < motion >& motions, softness soft, contact_constraint& out ) {

	const motion& first = motions [ a.motion ];
	const motion& second = motions [ b.motion ];

	out.contact = index;
	out.a = a.motion;
	out.b = b.motion;
	out.normal = from.found.normal;
	frames_tangents ( out.normal, out.tangents [ 0 ], out.tangents [ 1 ] );
	out.friction = from.friction;
	out.restitution = from.restitution;
	out.soft = soft;
	out.count = from.found.count;

	for ( int32_t k = 0; k < out.count; k++ ) {

		const manifold_point& found = from.found.points [ k ];
		contact_point_state& point = out.points [ k ];

		point = contact_point_state ( );
		point.anchor_a = found.point - a.center;
		point.anchor_b = found.point - b.center;
		point.base_separation = found.separation - stock::dot ( point.anchor_b - point.anchor_a, out.normal );
		point.normal_impulse = found.normal_impulse;
		point.tangent_impulse [ 0 ] = found.tangent_impulse [ 0 ];
		point.tangent_impulse [ 1 ] = found.tangent_impulse [ 1 ];
		point.normal_mass = contacts_effective ( first, second, point.anchor_a, point.anchor_b, out.normal );
		point.tangent_mass [ 0 ] = contacts_effective ( first, second, point.anchor_a, point.anchor_b, out.tangents [ 0 ] );
		point.tangent_mass [ 1 ] = contacts_effective ( first, second, point.anchor_a, point.anchor_b, out.tangents [ 1 ] );

		stock::vector3 relative = bodies_point_velocity ( second, point.anchor_b ) - bodies_point_velocity ( first, point.anchor_a );

		point.relative_velocity = stock::dot ( out.normal, relative );

	}

}

void physics::contacts_warm ( contact_constraint& one, stock::list < motion >& motions ) {

	motion& a = motions [ one.a ];
	motion& b = motions [ one.b ];

	for ( int32_t k = 0; k < one.count; k++ ) {

		const contact_point_state& point = one.points [ k ];
		stock::vector3 push = one.normal * point.normal_impulse + one.tangents [ 0 ] * point.tangent_impulse [ 0 ] + one.tangents [ 1 ] * point.tangent_impulse [ 1 ];

		bodies_apply ( a, b, point.anchor_a, point.anchor_b, push, { 0.0f, 0.0f, 0.0f } );

	}

}

void physics::contacts_solve ( contact_constraint& one, stock::list < motion >& motions, float inverse_step, float push_most, bool use_bias ) {

	motion& a = motions [ one.a ];
	motion& b = motions [ one.b ];
	stock::vector3 moved = b.delta_position - a.delta_position;
	stock::vector3 zero;

	for ( int32_t k = 0; k < one.count; k++ ) {

		contact_point_state& point = one.points [ k ];
		stock::vector3 now_a = stock::rotate ( a.delta_rotation, point.anchor_a );
		stock::vector3 now_b = stock::rotate ( b.delta_rotation, point.anchor_b );
		float separation = stock::dot ( moved + now_b - now_a, one.normal ) + point.base_separation;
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

		stock::vector3 relative = bodies_point_velocity ( b, point.anchor_b ) - bodies_point_velocity ( a, point.anchor_a );
		float along = stock::dot ( relative, one.normal );
		float impulse = -point.normal_mass * mass_scale * ( along + bias ) - impulse_scale * point.normal_impulse;
		float total = stock::max ( point.normal_impulse + impulse, 0.0f );

		impulse = total - point.normal_impulse;
		point.normal_impulse = total;
		point.most_impulse = stock::max ( point.most_impulse, impulse );
		bodies_apply ( a, b, point.anchor_a, point.anchor_b, one.normal * impulse, zero );

	}

	for ( int32_t k = 0; k < one.count; k++ ) {

		contact_point_state& point = one.points [ k ];
		stock::vector3 relative = bodies_point_velocity ( b, point.anchor_b ) - bodies_point_velocity ( a, point.anchor_a );
		float first = point.tangent_impulse [ 0 ] - point.tangent_mass [ 0 ] * stock::dot ( relative, one.tangents [ 0 ] );
		float second = point.tangent_impulse [ 1 ] - point.tangent_mass [ 1 ] * stock::dot ( relative, one.tangents [ 1 ] );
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
		bodies_apply ( a, b, point.anchor_a, point.anchor_b, one.tangents [ 0 ] * change_first + one.tangents [ 1 ] * change_second, zero );

	}

}

void physics::contacts_bounce ( contact_constraint& one, stock::list < motion >& motions, float threshold ) {

	if ( one.restitution == 0.0f )
		return;

	motion& a = motions [ one.a ];
	motion& b = motions [ one.b ];
	stock::vector3 zero;

	for ( int32_t k = 0; k < one.count; k++ ) {

		contact_point_state& point = one.points [ k ];

		if ( point.relative_velocity > -threshold || point.most_impulse == 0.0f )
			continue;

		stock::vector3 relative = bodies_point_velocity ( b, point.anchor_b ) - bodies_point_velocity ( a, point.anchor_a );
		float along = stock::dot ( relative, one.normal );
		float impulse = -point.normal_mass * ( along + one.restitution * point.relative_velocity );
		float total = stock::max ( point.normal_impulse + impulse, 0.0f );

		impulse = total - point.normal_impulse;
		point.normal_impulse = total;
		point.most_impulse = stock::max ( point.most_impulse, impulse );
		bodies_apply ( a, b, point.anchor_a, point.anchor_b, one.normal * impulse, zero );

	}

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