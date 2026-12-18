#include "physics/dynamics/joints/joints.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"

void physics::joints_prepare ( joint& one, const body& a, const body& b, softness soft, float step ) {

	one.motion_a = a.motion;
	one.motion_b = b.motion;
	one.rotation_a = a.place.rotation;
	one.rotation_b = b.place.rotation;
	one.anchor_a = stock::rotate ( a.place.rotation, one.local_anchor_a - a.local_center );
	one.anchor_b = stock::rotate ( b.place.rotation, one.local_anchor_b - b.local_center );
	one.delta_center = b.center - a.center;
	one.soft = soft;
	one.spring_soft = frames_soft ( one.hertz, one.damping, step );

}

physics::joint_frame physics::joints_frame ( const joint& one, const stock::list < motion >& motions ) {

	const motion& a = motions [ one.motion_a ];
	const motion& b = motions [ one.motion_b ];
	joint_frame now;

	now.anchor_a = stock::rotate ( a.delta_rotation, one.anchor_a );
	now.anchor_b = stock::rotate ( b.delta_rotation, one.anchor_b );
	now.apart = one.delta_center + ( b.delta_position - a.delta_position ) + now.anchor_b - now.anchor_a;
	now.frame_a = stock::normalize ( a.delta_rotation * one.rotation_a ) * one.frame_a;
	now.frame_b = stock::normalize ( b.delta_rotation * one.rotation_b ) * one.frame_b;
	now.axis = stock::rotate ( now.frame_a, { 0.0f, 0.0f, 1.0f } );
	now.side [ 0 ] = stock::rotate ( now.frame_a, { 1.0f, 0.0f, 0.0f } );
	now.side [ 1 ] = stock::rotate ( now.frame_a, { 0.0f, 1.0f, 0.0f } );

	return now;

}

void physics::joints_warm ( joint& one, stock::list < motion >& motions ) {

	motion& a = motions [ one.motion_a ];
	motion& b = motions [ one.motion_b ];
	joint_frame now = joints_frame ( one, motions );
	stock::vector3 zero;
	float axial = one.motor_impulse + one.lower_impulse - one.upper_impulse;

	switch ( one.kind ) {

		case joint_kind::BALL:
			bodies_apply ( a, b, now.anchor_a, now.anchor_b, one.linear_impulse, zero );
			break;

		case joint_kind::FIXED:
			bodies_apply ( a, b, now.anchor_a, now.anchor_b, one.linear_impulse, one.angular_impulse );
			break;

		case joint_kind::HINGE:
			bodies_apply ( a, b, now.anchor_a, now.anchor_b, one.linear_impulse, now.side [ 0 ] * one.side_impulse [ 0 ] + now.side [ 1 ] * one.side_impulse [ 1 ] + now.axis * axial );
			break;

		case joint_kind::SLIDER:
			bodies_apply ( a, b, now.apart + now.anchor_a, now.anchor_b, now.side [ 0 ] * one.side_impulse [ 0 ] + now.side [ 1 ] * one.side_impulse [ 1 ] + now.axis * axial, one.angular_impulse );
			break;

		default:
			bodies_apply ( a, b, now.anchor_a, now.anchor_b, stock::normalize ( now.apart ) * ( one.axial_impulse + one.spring_impulse + one.lower_impulse - one.upper_impulse ), zero );
			break;

	}

}

void physics::joints_solve ( joint& one, stock::list < motion >& motions, float step, float inverse_step, bool use_bias ) {

	motion& a = motions [ one.motion_a ];
	motion& b = motions [ one.motion_b ];
	joint_frame now = joints_frame ( one, motions );

	switch ( one.kind ) {

		case joint_kind::BALL:
			joints_point ( one, a, b, now, use_bias );
			break;

		case joint_kind::FIXED:
			joints_weld ( one, a, b, now, use_bias );
			joints_point ( one, a, b, now, use_bias );
			break;

		case joint_kind::HINGE:
			joints_hinge ( one, a, b, now, step, inverse_step, use_bias );
			joints_point ( one, a, b, now, use_bias );
			break;

		case joint_kind::SLIDER:
			joints_slider ( one, a, b, now, step, inverse_step, use_bias );
			break;

		default:
			joints_distance ( one, a, b, now, inverse_step, use_bias );
			break;

	}

}

float physics::joints_twist ( stock::quaternion frame_a, stock::quaternion frame_b ) {

	stock::quaternion relative = stock::conjugate ( frame_a ) * frame_b;

	if ( relative.w < 0.0f )
		relative = { -relative.x, -relative.y, -relative.z, -relative.w };

	return 2.0f * stock::atan2 ( relative.z, relative.w );

}

stock::matrix3 physics::joints_safe_inverse ( const stock::matrix3& k ) {

	stock::matrix3 held = k;
	bool empty [ 3 ] = { };
	auto at = [ ] ( stock::matrix3& m, int32_t row, int32_t column ) -> float& {

		stock::vector3& part = m.columns [ column ];

		return row == 0 ? part.x : row == 1 ? part.y : part.z;

	};

	for ( int32_t i = 0; i < 3; i++ ) {

		if ( at ( held, i, i ) > FRAMES_TINY )
			continue;

		empty [ i ] = true;

		for ( int32_t j = 0; j < 3; j++ ) {

			at ( held, i, j ) = 0.0f;
			at ( held, j, i ) = 0.0f;

		}

		at ( held, i, i ) = 1.0f;

	}

	stock::matrix3 inverse;

	if ( !stock::invert ( held, inverse ) )
		return stock::diagonal ( { 0.0f, 0.0f, 0.0f } );

	for ( int32_t i = 0; i < 3; i++ ) {

		if ( !empty [ i ] )
			continue;

		for ( int32_t j = 0; j < 3; j++ ) {

			at ( inverse, i, j ) = 0.0f;
			at ( inverse, j, i ) = 0.0f;

		}

	}

	return inverse;

}

void physics::joints_solve_two ( float k00, float k01, float k11, float r0, float r1, float& out0, float& out1 ) {

	bool empty0 = !( k00 > FRAMES_TINY );
	bool empty1 = !( k11 > FRAMES_TINY );

	out0 = 0.0f;
	out1 = 0.0f;

	if ( empty0 && empty1 )
		return;

	if ( empty0 ) {

		out1 = r1 / k11;

		return;

	}

	if ( empty1 ) {

		out0 = r0 / k00;

		return;

	}

	float determinant = k00 * k11 - k01 * k01;

	if ( !( determinant > FRAMES_TINY * k00 * k11 ) )
		return;

	out0 = ( k11 * r0 - k01 * r1 ) / determinant;
	out1 = ( k00 * r1 - k01 * r0 ) / determinant;

}

float physics::joints_row_mass ( const motion& a, const motion& b, stock::vector3 turn_a, stock::vector3 turn_b, stock::vector3 direction ) {

	float k = stock::dot ( direction, ( a.inverse_mass + b.inverse_mass ) * direction ) + stock::dot ( turn_a, a.inverse_inertia * turn_a ) + stock::dot ( turn_b, b.inverse_inertia * turn_b );

	return k > 0.0f ? 1.0f / k : 0.0f;

}

float physics::joints_limit ( float gap, float rate, float mass, float accumulated, softness soft, float inverse_step, bool use_bias, float& total ) {

	float bias = 0.0f;
	float mass_scale = 1.0f;
	float impulse_scale = 0.0f;

	if ( gap > 0.0f ) {

		bias = gap * inverse_step;

	} else if ( use_bias ) {

		bias = soft.bias_rate * gap;
		mass_scale = soft.mass_scale;
		impulse_scale = soft.impulse_scale;

	}

	float impulse = -mass * mass_scale * ( rate + bias ) - impulse_scale * accumulated;

	total = stock::max ( accumulated + impulse, 0.0f );

	return total - accumulated;

}

void physics::joints_point ( joint& one, motion& a, motion& b, const joint_frame& now, bool use_bias ) {

	stock::vector3 bias;
	float mass_scale = 1.0f;
	float impulse_scale = 0.0f;

	if ( use_bias ) {

		bias = now.apart * one.soft.bias_rate;
		mass_scale = one.soft.mass_scale;
		impulse_scale = one.soft.impulse_scale;

	}

	stock::vector3 rate = bodies_point_velocity ( b, now.anchor_b ) - bodies_point_velocity ( a, now.anchor_a );
	stock::matrix3 turn_a = stock::skew ( now.anchor_a );
	stock::matrix3 turn_b = stock::skew ( now.anchor_b );
	stock::matrix3 k = stock::diagonal ( a.inverse_mass + b.inverse_mass ) - turn_a * a.inverse_inertia * turn_a - turn_b * b.inverse_inertia * turn_b;
	stock::vector3 impulse = -( joints_safe_inverse ( k ) * ( rate + bias ) ) * mass_scale - one.linear_impulse * impulse_scale;

	one.linear_impulse = one.linear_impulse + impulse;
	bodies_apply ( a, b, now.anchor_a, now.anchor_b, impulse, { 0.0f, 0.0f, 0.0f } );

}

void physics::joints_weld ( joint& one, motion& a, motion& b, const joint_frame& now, bool use_bias ) {

	stock::quaternion relative = stock::conjugate ( now.frame_a ) * now.frame_b;

	if ( relative.w < 0.0f )
		relative = { -relative.x, -relative.y, -relative.z, -relative.w };

	stock::vector3 error = stock::rotate ( now.frame_a, { 2.0f * relative.x, 2.0f * relative.y, 2.0f * relative.z } );
	stock::vector3 bias;
	float mass_scale = 1.0f;
	float impulse_scale = 0.0f;

	if ( use_bias ) {

		bias = error * one.soft.bias_rate;
		mass_scale = one.soft.mass_scale;
		impulse_scale = one.soft.impulse_scale;

	}

	stock::vector3 rate = b.angular_velocity - a.angular_velocity;
	stock::vector3 impulse = -( joints_safe_inverse ( a.inverse_inertia + b.inverse_inertia ) * ( rate + bias ) ) * mass_scale - one.angular_impulse * impulse_scale;

	one.angular_impulse = one.angular_impulse + impulse;
	a.angular_velocity = a.angular_velocity - a.inverse_inertia * impulse;
	b.angular_velocity = b.angular_velocity + b.inverse_inertia * impulse;

}

void physics::joints_hinge ( joint& one, motion& a, motion& b, const joint_frame& now, float step, float inverse_step, bool use_bias ) {

	stock::matrix3 sum = a.inverse_inertia + b.inverse_inertia;
	float axial_k = stock::dot ( now.axis, sum * now.axis );
	float axial_mass = axial_k > 0.0f ? 1.0f / axial_k : 0.0f;

	auto turn = [ & ] ( stock::vector3 impulse ) {

		a.angular_velocity = a.angular_velocity - a.inverse_inertia * impulse;
		b.angular_velocity = b.angular_velocity + b.inverse_inertia * impulse;

	};

	if ( one.motor ) {

		float rate = stock::dot ( now.axis, b.angular_velocity - a.angular_velocity ) - one.motor_speed;
		float impulse = -axial_mass * rate;
		float before = one.motor_impulse;
		float most = one.motor_most * step;

		one.motor_impulse = stock::clamp ( before + impulse, -most, most );
		turn ( now.axis * ( one.motor_impulse - before ) );

	}

	if ( one.limit ) {

		float angle = joints_twist ( now.frame_a, now.frame_b );
		float total = 0.0f;
		float change = joints_limit ( angle - one.lower, stock::dot ( now.axis, b.angular_velocity - a.angular_velocity ), axial_mass, one.lower_impulse, one.soft, inverse_step, use_bias, total );

		one.lower_impulse = total;
		turn ( now.axis * change );
		change = joints_limit ( one.upper - angle, stock::dot ( now.axis, a.angular_velocity - b.angular_velocity ), axial_mass, one.upper_impulse, one.soft, inverse_step, use_bias, total );
		one.upper_impulse = total;
		turn ( now.axis * -change );

	}

	stock::vector3 other = stock::rotate ( now.frame_b, { 0.0f, 0.0f, 1.0f } );
	stock::vector3 error = stock::cross ( now.axis, other );
	stock::vector3 relative = b.angular_velocity - a.angular_velocity;
	float r0 = stock::dot ( now.side [ 0 ], relative );
	float r1 = stock::dot ( now.side [ 1 ], relative );
	float mass_scale = 1.0f;
	float impulse_scale = 0.0f;

	if ( use_bias ) {

		r0 += one.soft.bias_rate * stock::dot ( now.side [ 0 ], error );
		r1 += one.soft.bias_rate * stock::dot ( now.side [ 1 ], error );
		mass_scale = one.soft.mass_scale;
		impulse_scale = one.soft.impulse_scale;

	}

	float x0 = 0.0f;
	float x1 = 0.0f;

	joints_solve_two ( stock::dot ( now.side [ 0 ], sum * now.side [ 0 ] ), stock::dot ( now.side [ 0 ], sum * now.side [ 1 ] ), stock::dot ( now.side [ 1 ], sum * now.side [ 1 ] ), r0, r1, x0, x1 );

	float i0 = -x0 * mass_scale - impulse_scale * one.side_impulse [ 0 ];
	float i1 = -x1 * mass_scale - impulse_scale * one.side_impulse [ 1 ];

	one.side_impulse [ 0 ] += i0;
	one.side_impulse [ 1 ] += i1;
	turn ( now.side [ 0 ] * i0 + now.side [ 1 ] * i1 );

}

void physics::joints_slider ( joint& one, motion& a, motion& b, const joint_frame& now, float step, float inverse_step, bool use_bias ) {

	stock::vector3 offset_a = now.apart + now.anchor_a;
	stock::vector3 zero;
	float travel = stock::dot ( now.axis, now.apart );

	auto rate = [ & ] ( stock::vector3 direction ) {

		return stock::dot ( direction, b.velocity - a.velocity ) + stock::dot ( stock::cross ( now.anchor_b, direction ), b.angular_velocity ) - stock::dot ( stock::cross ( offset_a, direction ), a.angular_velocity );

	};

	float axial_mass = joints_row_mass ( a, b, stock::cross ( offset_a, now.axis ), stock::cross ( now.anchor_b, now.axis ), now.axis );

	if ( one.motor ) {

		float impulse = -axial_mass * ( rate ( now.axis ) - one.motor_speed );
		float before = one.motor_impulse;
		float most = one.motor_most * step;

		one.motor_impulse = stock::clamp ( before + impulse, -most, most );
		bodies_apply ( a, b, offset_a, now.anchor_b, now.axis * ( one.motor_impulse - before ), zero );

	}

	if ( one.limit ) {

		float total = 0.0f;
		float change = joints_limit ( travel - one.lower, rate ( now.axis ), axial_mass, one.lower_impulse, one.soft, inverse_step, use_bias, total );

		one.lower_impulse = total;
		bodies_apply ( a, b, offset_a, now.anchor_b, now.axis * change, zero );
		change = joints_limit ( one.upper - travel, -rate ( now.axis ), axial_mass, one.upper_impulse, one.soft, inverse_step, use_bias, total );
		one.upper_impulse = total;
		bodies_apply ( a, b, offset_a, now.anchor_b, now.axis * -change, zero );

	}

	joints_weld ( one, a, b, now, use_bias );

	stock::vector3 turn_a [ 2 ] = { stock::cross ( offset_a, now.side [ 0 ] ), stock::cross ( offset_a, now.side [ 1 ] ) };
	stock::vector3 turn_b [ 2 ] = { stock::cross ( now.anchor_b, now.side [ 0 ] ), stock::cross ( now.anchor_b, now.side [ 1 ] ) };
	stock::vector3 moving = a.inverse_mass + b.inverse_mass;
	float k [ 2 ] [ 2 ] = { };

	for ( int32_t i = 0; i < 2; i++ )
		for ( int32_t j = 0; j < 2; j++ )
			k [ i ] [ j ] = stock::dot ( now.side [ i ], moving * now.side [ j ] ) + stock::dot ( turn_a [ i ], a.inverse_inertia * turn_a [ j ] ) + stock::dot ( turn_b [ i ], b.inverse_inertia * turn_b [ j ] );

	float r0 = rate ( now.side [ 0 ] );
	float r1 = rate ( now.side [ 1 ] );
	float mass_scale = 1.0f;
	float impulse_scale = 0.0f;

	if ( use_bias ) {

		r0 += one.soft.bias_rate * stock::dot ( now.side [ 0 ], now.apart );
		r1 += one.soft.bias_rate * stock::dot ( now.side [ 1 ], now.apart );
		mass_scale = one.soft.mass_scale;
		impulse_scale = one.soft.impulse_scale;

	}

	float x0 = 0.0f;
	float x1 = 0.0f;

	joints_solve_two ( k [ 0 ] [ 0 ], k [ 0 ] [ 1 ], k [ 1 ] [ 1 ], r0, r1, x0, x1 );

	float i0 = -x0 * mass_scale - impulse_scale * one.side_impulse [ 0 ];
	float i1 = -x1 * mass_scale - impulse_scale * one.side_impulse [ 1 ];

	one.side_impulse [ 0 ] += i0;
	one.side_impulse [ 1 ] += i1;
	bodies_apply ( a, b, offset_a, now.anchor_b, now.side [ 0 ] * i0 + now.side [ 1 ] * i1, zero );

}

void physics::joints_distance ( joint& one, motion& a, motion& b, const joint_frame& now, float inverse_step, bool use_bias ) {

	float length = stock::length ( now.apart );

	if ( !( length > 1.0e-6f ) )
		return;

	stock::vector3 unit = now.apart / length;
	stock::vector3 zero;
	float mass = joints_row_mass ( a, b, stock::cross ( now.anchor_a, unit ), stock::cross ( now.anchor_b, unit ), unit );

	auto rate = [ & ] ( ) {

		return stock::dot ( unit, bodies_point_velocity ( b, now.anchor_b ) - bodies_point_velocity ( a, now.anchor_a ) );

	};

	if ( one.kind == joint_kind::SPRING && one.hertz > 0.0f ) {

		float stretch = length - one.length;
		float impulse = -one.spring_soft.mass_scale * mass * ( rate ( ) + one.spring_soft.bias_rate * stretch ) - one.spring_soft.impulse_scale * one.spring_impulse;

		one.spring_impulse += impulse;
		bodies_apply ( a, b, now.anchor_a, now.anchor_b, unit * impulse, zero );

	}

	if ( one.kind == joint_kind::DISTANCE && !one.limit ) {

		float bias = 0.0f;
		float mass_scale = 1.0f;
		float impulse_scale = 0.0f;

		if ( use_bias ) {

			bias = one.soft.bias_rate * ( length - one.length );
			mass_scale = one.soft.mass_scale;
			impulse_scale = one.soft.impulse_scale;

		}

		float impulse = -mass_scale * mass * ( rate ( ) + bias ) - impulse_scale * one.axial_impulse;

		one.axial_impulse += impulse;
		bodies_apply ( a, b, now.anchor_a, now.anchor_b, unit * impulse, zero );

	}

	if ( one.limit ) {

		float total = 0.0f;
		float change = joints_limit ( length - one.lower, rate ( ), mass, one.lower_impulse, one.soft, inverse_step, use_bias, total );

		one.lower_impulse = total;
		bodies_apply ( a, b, now.anchor_a, now.anchor_b, unit * change, zero );
		change = joints_limit ( one.upper - length, -rate ( ), mass, one.upper_impulse, one.soft, inverse_step, use_bias, total );
		one.upper_impulse = total;
		bodies_apply ( a, b, now.anchor_a, now.anchor_b, unit * -change, zero );

	}

}