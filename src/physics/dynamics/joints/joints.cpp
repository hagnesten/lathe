#include "physics/dynamics/joints/joints.h"
#include "physics/dynamics/axes/axes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"

physics::joint physics::joints_make ( const joint_definition& made, const body& a, const body& b ) {

	bool apart = made.kind == joint_kind::DISTANCE || made.kind == joint_kind::SPRING;
	stock::vector3 anchor_b = apart ? made.anchor_b : made.anchor;
	stock::quaternion frame = joints_facing ( made.axis, made.side );
	joint one;

	static_cast < joint_traits& > ( one ) = made;
	joints_set_axes ( one );
	one.alive = true;
	one.local_anchor_a = pose_point_back ( bodies_pose ( a, made.block ), made.anchor );
	one.local_anchor_b = pose_point_back ( bodies_pose ( b, made.block ), anchor_b );
	one.frame_a = stock::normalize ( stock::conjugate ( a.place.rotation ) * frame );
	one.frame_b = stock::normalize ( stock::conjugate ( b.place.rotation ) * frame );

	if ( made.length < 0.0f )
		one.length = stock::length ( anchor_b - made.anchor );

	return one;

}

void physics::joints_prepare ( joint& one, const body& a, const body& b, softness soft, float step ) {

	one.motion_a = a.motion;
	one.motion_b = b.motion;
	one.rotation_a = a.place.rotation;
	one.rotation_b = b.place.rotation;
	one.anchor_a = stock::rotate ( a.place.rotation, one.local_anchor_a - a.local_center );
	one.anchor_b = stock::rotate ( b.place.rotation, one.local_anchor_b - b.local_center );
	one.delta_center = bodies_center ( b, a.block ) - a.center;
	one.soft = soft;
	one.spring_soft = frames_soft ( one.hertz, one.damping, step );
	one.pose_soft = frames_soft ( one.axes.pose_hertz, one.axes.pose_damping, step );

	for ( int32_t i = 0; i < 3; i++ )
		one.move_soft [ i ] = frames_soft ( one.axes.move_spring [ i ].hertz, one.axes.move_spring [ i ].damping, step );

}

stock::quaternion physics::joints_facing ( stock::vector3 axis, stock::vector3 side ) {

	stock::vector3 up = stock::normalize ( axis );

	if ( stock::length_squared ( up ) == 0.0f )
		up = { 0.0f, 1.0f, 0.0f };

	stock::vector3 across = stock::normalize ( side - up * stock::dot ( side, up ) );

	if ( stock::length_squared ( across ) == 0.0f )
		return stock::rotation_between ( { 0.0f, 0.0f, 1.0f }, up );

	stock::matrix3 made;

	made.columns [ 0 ] = across;
	made.columns [ 1 ] = stock::cross ( up, across );
	made.columns [ 2 ] = up;

	return stock::normalize ( stock::from_matrix ( made ) );

}

void physics::joints_set_axes ( joint_traits& one ) {

	joint_axes& axes = one.axes;

	if ( one.kind == joint_kind::CONE ) {

		for ( axis_hold& move : axes.move )
			move = axis_hold::HELD;

		for ( int32_t i = 0; i < 2; i++ )
			axes.turn [ i ] = axes.swing [ i ] > 0.0f ? axis_hold::RANGED : axis_hold::LOOSE;

		axes.turn [ 2 ] = one.limit ? axis_hold::RANGED : axis_hold::LOOSE;

	} else if ( one.kind == joint_kind::PULL ) {

		for ( int32_t i = 0; i < 3; i++ ) {

			axes.move [ i ] = axis_hold::LOOSE;
			axes.turn [ i ] = axis_hold::LOOSE;

		}

	} else if ( one.kind == joint_kind::WHEEL ) {

		axes = joint_axes ( );
		axes.move [ 0 ] = one.limit ? axis_hold::RANGED : axis_hold::LOOSE;
		axes.move_low [ 0 ] = one.lower;
		axes.move_high [ 0 ] = one.upper;
		axes.move_spring [ 0 ].on = one.hertz > 0.0f;
		axes.move_spring [ 0 ].hertz = one.hertz;
		axes.move_spring [ 0 ].damping = one.damping;
		axes.turn [ 0 ] = axis_hold::HELD;
		axes.turn [ 1 ] = axis_hold::HELD;

	}

}

void physics::joints_turn ( motion& a, motion& b, stock::vector3 impulse ) {

	a.angular_velocity = a.angular_velocity - a.inverse_inertia * impulse;
	b.angular_velocity = b.angular_velocity + b.inverse_inertia * impulse;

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

physics::joint_push physics::joints_push ( const joint& one, const joint_frame& now ) {

	joint_push made;
	float axial = one.motor_impulse + one.lower_impulse - one.upper_impulse;

	made.offset_a = now.anchor_a;
	made.offset_b = now.anchor_b;

	switch ( one.kind ) {

		case joint_kind::BALL:
		case joint_kind::FIXED:
			made.linear = one.linear_impulse;
			made.angular = one.angular_impulse;
			break;

		case joint_kind::HINGE:
			made.linear = one.linear_impulse;
			made.angular = now.side [ 0 ] * one.side_impulse [ 0 ] + now.side [ 1 ] * one.side_impulse [ 1 ] + now.axis * axial;
			break;

		case joint_kind::SLIDER:
			made.offset_a = now.apart + now.anchor_a;
			made.linear = now.side [ 0 ] * one.side_impulse [ 0 ] + now.side [ 1 ] * one.side_impulse [ 1 ] + now.axis * axial;
			made.angular = one.angular_impulse;
			break;

		case joint_kind::DISTANCE:
		case joint_kind::SPRING:
			made.linear = stock::normalize ( now.apart ) * ( one.axial_impulse + one.spring_impulse + one.lower_impulse - one.upper_impulse );
			break;

		default:
			axes_push ( one, now, made );
			break;

	}

	return made;

}

void physics::joints_warm ( joint& one, stock::list < motion >& motions ) {

	joint_push push = joints_push ( one, joints_frame ( one, motions ) );

	bodies_apply ( motions [ one.motion_a ], motions [ one.motion_b ], push.offset_a, push.offset_b, push.linear, push.angular );

}

void physics::joints_measure ( joint& one, const stock::list < motion >& motions, float inverse_step ) {

	joint_push push = joints_push ( one, joints_frame ( one, motions ) );

	one.force = stock::length ( push.linear ) * inverse_step;
	one.torque = stock::length ( push.angular ) * inverse_step;

}

void physics::joints_solve ( joint& one, stock::list < motion >& motions, float step, float inverse_step, bool use_bias ) {

	motion& a = motions [ one.motion_a ];
	motion& b = motions [ one.motion_b ];
	joint_frame now = joints_frame ( one, motions );

	switch ( one.kind ) {

		case joint_kind::BALL:

			if ( !one.direct )
				joints_point ( one, a, b, now, use_bias );

			break;

		case joint_kind::FIXED:

			if ( one.direct )
				break;

			joints_weld ( one, a, b, now, use_bias );
			joints_point ( one, a, b, now, use_bias );
			break;

		case joint_kind::HINGE:

			if ( one.direct )
				break;

			joints_hinge ( one, a, b, now, step, inverse_step, use_bias );
			joints_align ( one, a, b, now, use_bias );
			joints_point ( one, a, b, now, use_bias );
			break;

		case joint_kind::SLIDER:

			if ( !one.direct )
				joints_slider ( one, a, b, now, step, inverse_step, use_bias );

			break;

		case joint_kind::DISTANCE:
		case joint_kind::SPRING:
			joints_distance ( one, a, b, now, inverse_step, use_bias );
			break;

		default:
			axes_solve ( one, a, b, now, step, inverse_step, use_bias );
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

stock::vector3 physics::joints_lean ( const joint_frame& now ) {

	return stock::cross ( now.axis, stock::rotate ( now.frame_b, { 0.0f, 0.0f, 1.0f } ) );

}

stock::vector3 physics::joints_turned ( const joint_frame& now ) {

	stock::quaternion relative = stock::conjugate ( now.frame_a ) * now.frame_b;

	if ( relative.w < 0.0f )
		relative = { -relative.x, -relative.y, -relative.z, -relative.w };

	return stock::rotate ( now.frame_a, { 2.0f * relative.x, 2.0f * relative.y, 2.0f * relative.z } );

}

void physics::joints_weld ( joint& one, motion& a, motion& b, const joint_frame& now, bool use_bias ) {

	stock::vector3 bias;

	float mass_scale = 1.0f;
	float impulse_scale = 0.0f;

	if ( use_bias ) {

		bias = joints_turned ( now ) * one.soft.bias_rate;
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

	if ( one.motor || one.drive.on ) {

		float rate = stock::dot ( now.axis, b.angular_velocity - a.angular_velocity ) - joints_drive_speed ( one, now, step );
		float impulse = -axial_mass * rate;
		float before = one.motor_impulse;
		float most = joints_drive_most ( one ) * step;

		one.motor_impulse = stock::clamp ( before + impulse, -most, most );
		joints_turn ( a, b, now.axis * ( one.motor_impulse - before ) );

	}

	if ( one.limit ) {

		float angle = joints_twist ( now.frame_a, now.frame_b );
		float total = 0.0f;
		float change = joints_limit ( angle - one.lower, stock::dot ( now.axis, b.angular_velocity - a.angular_velocity ), axial_mass, one.lower_impulse, one.soft, inverse_step, use_bias, total );

		one.lower_impulse = total;
		joints_turn ( a, b, now.axis * change );
		change = joints_limit ( one.upper - angle, stock::dot ( now.axis, a.angular_velocity - b.angular_velocity ), axial_mass, one.upper_impulse, one.soft, inverse_step, use_bias, total );
		one.upper_impulse = total;
		joints_turn ( a, b, now.axis * -change );

	}

}

bool physics::joints_drives ( const joint& one, const body& a, const body& b ) {

	if ( !one.drive.on )
		return one.motor && one.motor_speed != 0.0f && one.motor_most > 0.0f;

	stock::vector3 axis = stock::rotate ( a.place.rotation * one.frame_a, { 0.0f, 0.0f, 1.0f } );
	stock::vector3 rate = one.kind == joint_kind::SLIDER ? b.velocity - a.velocity : b.angular_velocity - a.angular_velocity;

	return stock::abs ( stock::dot ( axis, rate ) ) > JOINTS_STILL;

}

float physics::joints_drive_off ( const joint& one, const joint_frame& now ) {

	if ( one.kind == joint_kind::SLIDER )
		return stock::dot ( now.axis, now.apart ) - one.drive.target;

	float off = joints_twist ( now.frame_a, now.frame_b ) - one.drive.target;

	if ( one.limit )
		return off;

	return off > stock::pi_float ? off - 2.0f * stock::pi_float : off < -stock::pi_float ? off + 2.0f * stock::pi_float : off;

}

float physics::joints_drive_most ( const joint& one ) {

	return one.drive.on ? one.drive.most : one.motor_most;

}

float physics::joints_drive_speed ( const joint& one, const joint_frame& now, float step ) {

	if ( !one.drive.on )
		return one.motor_speed;

	float stiff = step * one.drive_stiff + one.drive_ease;

	return stiff > 0.0f ? -one.drive_stiff * joints_drive_off ( one, now ) / stiff : 0.0f;

}

void physics::joints_align ( joint& one, motion& a, motion& b, const joint_frame& now, bool use_bias ) {

	stock::matrix3 sum = a.inverse_inertia + b.inverse_inertia;
	stock::vector3 error = joints_lean ( now );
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
	joints_turn ( a, b, now.side [ 0 ] * i0 + now.side [ 1 ] * i1 );

}

void physics::joints_slider ( joint& one, motion& a, motion& b, const joint_frame& now, float step, float inverse_step, bool use_bias ) {

	stock::vector3 offset_a = now.apart + now.anchor_a;
	stock::vector3 zero;
	float travel = stock::dot ( now.axis, now.apart );

	auto rate = [ & ] ( stock::vector3 direction ) {

		return stock::dot ( direction, b.velocity - a.velocity ) + stock::dot ( stock::cross ( now.anchor_b, direction ), b.angular_velocity ) - stock::dot ( stock::cross ( offset_a, direction ), a.angular_velocity );

	};

	float axial_mass = joints_row_mass ( a, b, stock::cross ( offset_a, now.axis ), stock::cross ( now.anchor_b, now.axis ), now.axis );

	if ( one.motor || one.drive.on ) {

		float impulse = -axial_mass * ( rate ( now.axis ) - joints_drive_speed ( one, now, step ) );
		float before = one.motor_impulse;
		float most = joints_drive_most ( one ) * step;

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

	if ( one.kind == joint_kind::DISTANCE && !one.limit && !one.direct ) {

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