#include "physics/dynamics/axes/axes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"

bool physics::axes_welded ( const joint& one ) {

	return one.axes.turn [ 0 ] == axis_hold::HELD && one.axes.turn [ 1 ] == axis_hold::HELD && one.axes.turn [ 2 ] == axis_hold::HELD;

}

bool physics::axes_pinned ( const joint& one ) {

	return one.axes.move [ 0 ] == axis_hold::HELD && one.axes.move [ 1 ] == axis_hold::HELD && one.axes.move [ 2 ] == axis_hold::HELD;

}

stock::vector3 physics::axes_direction ( const joint_frame& now, int32_t axis ) {

	return axis == 0 ? now.side [ 0 ] : axis == 1 ? now.side [ 1 ] : now.axis;

}

stock::vector3 physics::axes_twist_direction ( const joint_frame& now ) {

	stock::vector3 other = stock::rotate ( now.frame_b, { 0.0f, 0.0f, 1.0f } );
	float along = stock::max ( 1.0f + stock::dot ( now.axis, other ), AXES_TURN_LEAST );

	return ( now.axis + other ) / along;

}

physics::axes_swing physics::axes_swing_of ( const joint& one, const joint_frame& now ) {

	axes_swing made;
	stock::vector3 other = stock::rotate ( now.frame_b, { 0.0f, 0.0f, 1.0f } );
	float along [ 2 ] = { -stock::dot ( other, now.side [ 1 ] ), stock::dot ( other, now.side [ 0 ] ) };
	float up = stock::dot ( other, now.axis );
	stock::vector3 across [ 2 ] = { stock::cross ( now.side [ 1 ], other ), stock::cross ( other, now.side [ 0 ] ) };
	const axis_hold* turn = one.axes.turn;

	made.aligned = turn [ 0 ] == axis_hold::HELD && turn [ 1 ] == axis_hold::HELD;

	if ( made.aligned )
		return made;

	if ( turn [ 0 ] == axis_hold::RANGED && turn [ 1 ] == axis_hold::RANGED ) {

		stock::vector3 cross = stock::cross ( now.axis, other );
		float size = stock::length ( cross );
		float angle = stock::atan2 ( size, up );

		made.rounded = true;
		made.round.value = stock::min ( one.axes.swing [ 0 ], one.axes.swing [ 1 ] );

		if ( size < AXES_SWING_STILL ) {

			if ( up < 0.0f ) {

				made.round.direction = now.side [ 0 ];
				made.round.value -= stock::pi_float;

			}

			return made;

		}

		stock::vector3 way = cross / size;
		float x = angle * stock::dot ( way, now.side [ 0 ] );
		float y = angle * stock::dot ( way, now.side [ 1 ] );
		float a = stock::max ( one.axes.swing [ 0 ], AXES_SWING_STILL );
		float b = stock::max ( one.axes.swing [ 1 ], AXES_SWING_STILL );
		float share = stock::sqrt ( x * x / ( a * a ) + y * y / ( b * b ) );
		stock::vector3 slope = now.side [ 0 ] * ( x / ( a * a * share ) ) + now.side [ 1 ] * ( y / ( b * b * share ) );
		float steep = stock::length ( slope );

		made.round.direction = slope / steep;
		made.round.value = ( 1.0f - share ) / steep;

		return made;

	}

	for ( int32_t i = 0; i < 2; i++ ) {

		if ( turn [ i ] == axis_hold::HELD ) {

			made.rows [ i ].direction = across [ i ];
			made.rows [ i ].value = along [ i ];

		} else if ( turn [ i ] == axis_hold::RANGED && turn [ 1 - i ] == axis_hold::HELD ) {

			made.rows [ i ].direction = now.side [ i ];
			made.rows [ i ].value = stock::atan2 ( along [ i ], up );

		} else if ( turn [ i ] == axis_hold::RANGED ) {

			float level = stock::sqrt ( stock::max ( 1.0f - along [ i ] * along [ i ], 0.0f ) );

			made.rows [ i ].direction = across [ i ] / stock::max ( level, AXES_TURN_LEAST );
			made.rows [ i ].value = stock::atan2 ( along [ i ], level );

		}

	}

	return made;

}

stock::vector3 physics::axes_turn_error ( const joint& one, const joint_frame& now ) {

	stock::quaternion wanted = stock::normalize ( now.frame_a * one.axes.pose_target );
	stock::quaternion off = now.frame_b * stock::conjugate ( wanted );

	if ( off.w < 0.0f )
		off = { -off.x, -off.y, -off.z, -off.w };

	stock::vector3 part = { off.x, off.y, off.z };
	float size = stock::length ( part );

	if ( size < AXES_SWING_STILL )
		return part * 2.0f;

	return part * ( 2.0f * stock::atan2 ( size, off.w ) / size );

}

void physics::axes_push ( const joint& one, const joint_frame& now, joint_push& out ) {

	if ( axes_pinned ( one ) ) {

		out.linear = one.linear_impulse;

	} else {

		out.offset_a = now.apart + now.anchor_a;

		for ( int32_t i = 0; i < 3; i++ )
			out.linear = out.linear + axes_direction ( now, i ) * ( one.move_spring_impulse [ i ] + one.move_lock_impulse [ i ] + one.move_low_impulse [ i ] - one.move_high_impulse [ i ] );

	}

	out.angular = one.pose_impulse;

	if ( axes_welded ( one ) ) {

		out.angular = out.angular + one.angular_impulse;

		return;

	}

	axes_swing swing = axes_swing_of ( one, now );

	if ( swing.aligned )
		out.angular = out.angular + now.side [ 0 ] * one.side_impulse [ 0 ] + now.side [ 1 ] * one.side_impulse [ 1 ];
	else if ( swing.rounded )
		out.angular = out.angular - swing.round.direction * one.swing_high_impulse [ 0 ];
	else
		for ( int32_t i = 0; i < 2; i++ )
			out.angular = out.angular + swing.rows [ i ].direction * ( one.side_impulse [ i ] + one.swing_low_impulse [ i ] - one.swing_high_impulse [ i ] );

	out.angular = out.angular + axes_twist_direction ( now ) * ( one.motor_impulse + one.axial_impulse + one.lower_impulse - one.upper_impulse );

}

void physics::axes_solve ( joint& one, motion& a, motion& b, const joint_frame& now, float step, float inverse_step, bool use_bias ) {

	if ( one.axes.pose )
		axes_pose ( one, a, b, now, step );

	if ( axes_welded ( one ) )
		joints_weld ( one, a, b, now, use_bias );
	else
		axes_turn ( one, a, b, now, step, inverse_step, use_bias );

	if ( one.direct )
		return;

	if ( axes_pinned ( one ) )
		joints_point ( one, a, b, now, use_bias );
	else
		axes_move ( one, a, b, now, step, inverse_step, use_bias );

}

void physics::axes_pose ( joint& one, motion& a, motion& b, const joint_frame& now, float step ) {

	stock::vector3 rate = b.angular_velocity - a.angular_velocity - stock::rotate ( now.frame_a, one.axes.pose_spin );
	stock::vector3 bias;
	float mass_scale = 1.0f;
	float impulse_scale = 0.0f;

	if ( one.axes.pose_hertz > 0.0f ) {

		bias = axes_turn_error ( one, now ) * one.pose_soft.bias_rate;
		mass_scale = one.pose_soft.mass_scale;
		impulse_scale = one.pose_soft.impulse_scale;

	}

	stock::vector3 before = one.pose_impulse;
	stock::vector3 change = -( joints_safe_inverse ( a.inverse_inertia + b.inverse_inertia ) * ( rate + bias ) ) * mass_scale - before * impulse_scale;
	stock::vector3 total = before + change;
	float most = one.axes.pose_most * step;
	float size = stock::length ( total );

	if ( size > most )
		total = size > 0.0f ? total * ( most / size ) : stock::vector3 ( );

	one.pose_impulse = total;
	joints_turn ( a, b, total - before );

}

void physics::axes_turn ( joint& one, motion& a, motion& b, const joint_frame& now, float step, float inverse_step, bool use_bias ) {

	stock::matrix3 sum = a.inverse_inertia + b.inverse_inertia;
	stock::vector3 twist = axes_twist_direction ( now );

	auto mass_of = [ & ] ( stock::vector3 direction ) {

		float k = stock::dot ( direction, sum * direction );

		return k > FRAMES_TINY ? 1.0f / k : 0.0f;

	};

	auto rate_of = [ & ] ( stock::vector3 direction ) {

		return stock::dot ( direction, b.angular_velocity - a.angular_velocity );

	};

	auto lock = [ & ] ( stock::vector3 direction, float error, float& held ) {

		float bias = use_bias ? one.soft.bias_rate * error : 0.0f;
		float mass_scale = use_bias ? one.soft.mass_scale : 1.0f;
		float impulse_scale = use_bias ? one.soft.impulse_scale : 0.0f;
		float impulse = -mass_of ( direction ) * mass_scale * ( rate_of ( direction ) + bias ) - impulse_scale * held;

		held += impulse;
		joints_turn ( a, b, direction * impulse );

	};

	auto limit = [ & ] ( stock::vector3 direction, float gap, float sign, float& held ) {

		float total = 0.0f;
		float change = joints_limit ( gap, sign * rate_of ( direction ), mass_of ( direction ), held, one.soft, inverse_step, use_bias, total );

		held = total;
		joints_turn ( a, b, direction * ( sign * change ) );

	};

	if ( one.motor ) {

		float before = one.motor_impulse;
		float most = one.motor_most * step;

		one.motor_impulse = stock::clamp ( before - mass_of ( twist ) * ( rate_of ( twist ) - one.motor_speed ), -most, most );
		joints_turn ( a, b, twist * ( one.motor_impulse - before ) );

	}

	if ( one.axes.turn [ 2 ] != axis_hold::LOOSE ) {

		float angle = joints_twist ( now.frame_a, now.frame_b );

		if ( one.axes.turn [ 2 ] == axis_hold::HELD ) {

			lock ( twist, angle, one.axial_impulse );

		} else {

			limit ( twist, angle - one.lower, 1.0f, one.lower_impulse );
			limit ( twist, one.upper - angle, -1.0f, one.upper_impulse );

		}

	}

	axes_swing swing = axes_swing_of ( one, now );

	if ( swing.aligned ) {

		joints_align ( one, a, b, now, use_bias );

	} else if ( swing.rounded ) {

		if ( stock::length_squared ( swing.round.direction ) > 0.0f )
			limit ( swing.round.direction, swing.round.value, -1.0f, one.swing_high_impulse [ 0 ] );
		else
			one.swing_high_impulse [ 0 ] = 0.0f;

	} else {

		for ( int32_t i = 0; i < 2; i++ ) {

			const axes_row& row = swing.rows [ i ];

			if ( one.axes.turn [ i ] == axis_hold::HELD ) {

				lock ( row.direction, row.value, one.side_impulse [ i ] );

			} else if ( one.axes.turn [ i ] == axis_hold::RANGED ) {

				limit ( row.direction, row.value + one.axes.swing [ i ], 1.0f, one.swing_low_impulse [ i ] );
				limit ( row.direction, one.axes.swing [ i ] - row.value, -1.0f, one.swing_high_impulse [ i ] );

			}

		}

	}

}

void physics::axes_move ( joint& one, motion& a, motion& b, const joint_frame& now, float step, float inverse_step, bool use_bias ) {

	stock::vector3 offset_a = now.apart + now.anchor_a;
	stock::vector3 zero;

	for ( int32_t i = 0; i < 3; i++ ) {

		stock::vector3 direction = axes_direction ( now, i );
		stock::vector3 turn_a = stock::cross ( offset_a, direction );
		stock::vector3 turn_b = stock::cross ( now.anchor_b, direction );
		const joint_spring& spring = one.axes.move_spring [ i ];
		float mass = joints_row_mass ( a, b, turn_a, turn_b, direction );
		float at = stock::dot ( direction, now.apart );

		auto rate = [ & ] ( ) {

			return stock::dot ( direction, b.velocity - a.velocity ) + stock::dot ( turn_b, b.angular_velocity ) - stock::dot ( turn_a, a.angular_velocity );

		};

		if ( spring.on && one.axes.move [ i ] != axis_hold::HELD ) {

			float before = one.move_spring_impulse [ i ];
			float most = spring.most * step;
			float impulse = 0.0f;

			if ( spring.hertz > 0.0f )
				impulse = -one.move_soft [ i ].mass_scale * mass * ( rate ( ) + one.move_soft [ i ].bias_rate * ( at - spring.target ) ) - one.move_soft [ i ].impulse_scale * before;
			else
				impulse = -mass * ( rate ( ) - spring.target );

			one.move_spring_impulse [ i ] = stock::clamp ( before + impulse, -most, most );
			bodies_apply ( a, b, offset_a, now.anchor_b, direction * ( one.move_spring_impulse [ i ] - before ), zero );

		}

		if ( one.axes.move [ i ] == axis_hold::RANGED ) {

			float total = 0.0f;
			float change = joints_limit ( at - one.axes.move_low [ i ], rate ( ), mass, one.move_low_impulse [ i ], one.soft, inverse_step, use_bias, total );

			one.move_low_impulse [ i ] = total;
			bodies_apply ( a, b, offset_a, now.anchor_b, direction * change, zero );
			change = joints_limit ( one.axes.move_high [ i ] - at, -rate ( ), mass, one.move_high_impulse [ i ], one.soft, inverse_step, use_bias, total );
			one.move_high_impulse [ i ] = total;
			bodies_apply ( a, b, offset_a, now.anchor_b, direction * -change, zero );

		} else if ( one.axes.move [ i ] == axis_hold::HELD ) {

			float bias = use_bias ? one.soft.bias_rate * at : 0.0f;
			float mass_scale = use_bias ? one.soft.mass_scale : 1.0f;
			float impulse_scale = use_bias ? one.soft.impulse_scale : 0.0f;
			float impulse = -mass_scale * mass * ( rate ( ) + bias ) - impulse_scale * one.move_lock_impulse [ i ];

			one.move_lock_impulse [ i ] += impulse;
			bodies_apply ( a, b, offset_a, now.anchor_b, direction * impulse, zero );

		}

	}

	stock::vector3 pulls = { one.move_spring_impulse [ 0 ], one.move_spring_impulse [ 1 ], one.move_spring_impulse [ 2 ] };
	float most = one.axes.move_most * step;
	float size = stock::length ( pulls );

	if ( !( size > most ) )
		return;

	float share = most / size;
	stock::vector3 back;

	for ( int32_t i = 0; i < 3; i++ ) {

		back = back + axes_direction ( now, i ) * ( one.move_spring_impulse [ i ] * ( share - 1.0f ) );
		one.move_spring_impulse [ i ] *= share;

	}

	bodies_apply ( a, b, offset_a, now.anchor_b, back, zero );

}