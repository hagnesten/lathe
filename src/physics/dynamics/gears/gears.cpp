#include "physics/dynamics/gears/gears.h"
#include "stock/math/scalar/scalar.h"

bool physics::gears_can_turn ( const joint& one ) {

	return one.alive && ( one.kind == joint_kind::HINGE || one.kind == joint_kind::WHEEL || one.kind == joint_kind::SLIDER );

}

bool physics::gears_fit ( const stock::list < joint >& joints, const joint_traits& one ) {

	for ( int32_t gear : one.gears )
		if ( gear < 0 || gear >= joints.count ( ) || !gears_can_turn ( joints [ gear ] ) )
			return false;

	return one.gears [ 0 ] != one.gears [ 1 ];

}

void physics::gears_prepare ( joint& one, stock::list < joint >& joints, const stock::list < body >& bodies, const stock::list < motion >& motions, softness soft, float step ) {

	joints_prepare ( one, bodies [ one.a ], bodies [ one.b ], soft, step );

	for ( int32_t gear : one.gears )
		joints_prepare ( joints [ gear ], bodies [ joints [ gear ].a ], bodies [ joints [ gear ].b ], soft, step );

	if ( one.phase == JOINTS_PHASE_NOW )
		one.phase = gears_row ( one, joints, motions ).phase;

}

void physics::gears_add ( gear_row& row, int32_t motion, stock::vector3 linear, stock::vector3 angular ) {

	for ( int32_t p = 0; p < row.count; p++ ) {

		if ( row.parts [ p ].motion != motion )
			continue;

		row.parts [ p ].linear = row.parts [ p ].linear + linear;
		row.parts [ p ].angular = row.parts [ p ].angular + angular;

		return;

	}

	gear_part& made = row.parts [ row.count++ ];

	made.motion = motion;
	made.linear = linear;
	made.angular = angular;

}

physics::gear_row physics::gears_row ( const joint& one, const stock::list < joint >& joints, const stock::list < motion >& motions ) {

	gear_row row;

	for ( int32_t g = 0; g < 2; g++ ) {

		const joint& held = joints [ one.gears [ g ] ];
		joint_frame now = joints_frame ( held, motions );
		float teeth = one.teeth [ g ];

		if ( held.kind == joint_kind::SLIDER ) {

			float scale = stock::tau_float * teeth;
			stock::vector3 way = now.axis * scale;

			row.phase += scale * stock::dot ( now.axis, now.apart );
			gears_add ( row, held.motion_a, -way, -stock::cross ( now.apart + now.anchor_a, way ) );
			gears_add ( row, held.motion_b, way, stock::cross ( now.anchor_b, way ) );

			continue;

		}

		stock::vector3 way = now.axis * teeth;

		row.phase += teeth * joints_twist ( now.frame_a, now.frame_b );
		gears_add ( row, held.motion_a, { 0.0f, 0.0f, 0.0f }, -way );
		gears_add ( row, held.motion_b, { 0.0f, 0.0f, 0.0f }, way );

	}

	return row;

}

void physics::gears_apply ( const gear_row& row, float impulse, stock::list < motion >& motions ) {

	for ( int32_t p = 0; p < row.count; p++ ) {

		motion& to = motions [ row.parts [ p ].motion ];

		to.velocity = to.velocity + bodies_held ( to, to.inverse_mass * row.parts [ p ].linear * impulse );
		to.angular_velocity = to.angular_velocity + to.inverse_inertia * row.parts [ p ].angular * impulse;

	}

}

void physics::gears_warm ( const joint& one, const stock::list < joint >& joints, stock::list < motion >& motions ) {

	gears_apply ( gears_row ( one, joints, motions ), one.axial_impulse, motions );

}

void physics::gears_solve ( joint& one, const stock::list < joint >& joints, stock::list < motion >& motions, bool use_bias ) {

	gear_row row = gears_row ( one, joints, motions );
	float k = 0.0f;
	float rate = 0.0f;

	for ( int32_t p = 0; p < row.count; p++ ) {

		const gear_part& part = row.parts [ p ];
		const motion& held = motions [ part.motion ];

		k += stock::dot ( part.linear, held.inverse_mass * part.linear ) + stock::dot ( part.angular, held.inverse_inertia * part.angular );
		rate += stock::dot ( part.linear, held.velocity ) + stock::dot ( part.angular, held.angular_velocity );

	}

	if ( !( k > FRAMES_TINY ) )
		return;

	float bias = 0.0f;
	float mass_scale = 1.0f;
	float impulse_scale = 0.0f;

	if ( use_bias ) {

		bias = one.soft.bias_rate * stock::remainder ( row.phase - one.phase, stock::tau_float );
		mass_scale = one.soft.mass_scale;
		impulse_scale = one.soft.impulse_scale;

	}

	float impulse = -mass_scale * ( rate + bias ) / k - impulse_scale * one.axial_impulse;

	one.axial_impulse += impulse;
	gears_apply ( row, impulse, motions );

}

void physics::gears_measure ( joint& one, const stock::list < joint >& joints, float inverse_step ) {

	float load = stock::abs ( one.axial_impulse * one.teeth [ 1 ] ) * inverse_step;
	bool slides = joints [ one.gears [ 1 ] ].kind == joint_kind::SLIDER;

	one.force = slides ? stock::tau_float * load : 0.0f;
	one.torque = slides ? 0.0f : load;

}