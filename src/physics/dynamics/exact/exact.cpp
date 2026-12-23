#include "physics/dynamics/exact/exact.h"
#include "physics/dynamics/axes/axes.h"
#include "physics/dynamics/space/space.h"
#include "stock/math/scalar/scalar.h"

bool physics::exact_fits ( const joint& one ) {

	switch ( one.kind ) {

		case joint_kind::BALL:
		case joint_kind::FIXED:
		case joint_kind::HINGE:
		case joint_kind::SLIDER:

			return one.exact;

		case joint_kind::DISTANCE:

			return one.exact && !one.limit;

		case joint_kind::CONE:
		case joint_kind::PER_AXIS:

			return one.exact && axes_pinned ( one ) && !axes_welded ( one );

		default:

			return false;

	}

}

bool physics::exact_moves ( const space& in, int32_t motion ) {

	return motion != BODIES_FIXED && in.bodies [ in.room.motions [ motion ].body ].kind == body_kind::DYNAMIC;

}

void physics::exact_plan ( space& in ) {

	exact_room& room = in.room.exact;

	room.links.clear ( );
	room.bodies.clear ( );
	room.groups.clear ( );
	room.waiting.clear ( );
	room.settles = false;

	for ( int32_t j : in.room.active_joints ) {

		in.joints [ j ].direct = false;

		if ( !exact_fits ( in.joints [ j ] ) )
			continue;

		room.waiting.push ( j );
		room.settles = room.settles || in.joints [ j ].settled;

	}

	if ( room.waiting.empty ( ) )
		return;

	room.places.fill ( in.room.motions.count ( ), -1 );
	room.heads.fill ( in.room.motions.count ( ), -1 );
	room.next.fill ( room.waiting.count ( ) * 2, -1 );

	for ( int32_t w = room.waiting.count ( ) - 1; w >= 0; w-- ) {

		const joint& one = in.joints [ room.waiting [ w ] ];
		const int32_t ends [ 2 ] = { in.bodies [ one.a ].motion, in.bodies [ one.b ].motion };

		for ( int32_t e = 1; e >= 0; e-- ) {

			if ( !exact_moves ( in, ends [ e ] ) )
				continue;

			room.next [ w * 2 + e ] = room.heads [ ends [ e ] ];
			room.heads [ ends [ e ] ] = w * 2 + e;

		}

	}

	for ( int32_t j : room.waiting ) {

		const joint& one = in.joints [ j ];
		int32_t a = in.bodies [ one.a ].motion;
		int32_t b = in.bodies [ one.b ].motion;

		if ( one.settled && exact_moves ( in, a ) != exact_moves ( in, b ) )
			exact_grow ( in, exact_moves ( in, a ) ? a : b );

	}

	for ( int32_t j : room.waiting ) {

		exact_grow ( in, in.bodies [ in.joints [ j ].a ].motion );
		exact_grow ( in, in.bodies [ in.joints [ j ].b ].motion );

	}

}

void physics::exact_grow ( space& in, int32_t root ) {

	exact_room& room = in.room.exact;

	if ( !exact_moves ( in, root ) || room.places [ root ] >= 0 )
		return;

	exact_group made;

	made.first_link = room.links.count ( );
	made.first_body = room.bodies.count ( );
	room.places [ root ] = room.bodies.count ( );
	room.bodies.emplace ( ).motion = root;

	for ( int32_t at = made.first_body; at < room.bodies.count ( ); at++ ) {

		for ( int32_t w = room.heads [ room.bodies [ at ].motion ]; w >= 0; w = room.next [ w ] ) {

			int32_t j = room.waiting [ w / 2 ];
			joint& one = in.joints [ j ];
			bool flipped = w % 2 == 0;
			int32_t other = in.bodies [ flipped ? one.b : one.a ].motion;
			bool moves = exact_moves ( in, other );

			if ( one.direct || ( moves && room.places [ other ] >= 0 ) )
				continue;

			one.direct = true;

			exact_link& link = room.links.emplace ( );

			link.joint = j;
			link.near = at;
			link.flipped = flipped;

			if ( !moves )
				continue;

			link.far = room.bodies.count ( );
			room.places [ other ] = room.bodies.count ( );
			room.bodies.emplace ( ).motion = other;

		}

	}

	made.links = room.links.count ( ) - made.first_link;
	made.bodies = room.bodies.count ( ) - made.first_body;
	room.groups.push ( made );

	for ( int32_t l = made.first_link; l < room.links.count ( ); l++ )
		if ( in.joints [ room.links [ l ].joint ].drive.on )
			exact_drive ( in, made, l );

}

void physics::exact_drive ( space& in, const exact_group& of, int32_t at ) {

	exact_room& room = in.room.exact;
	const exact_link& link = room.links [ at ];
	joint& one = in.joints [ link.joint ];
	stock::vector3 block = in.bodies [ one.a ].block;
	const pose& from = in.bodies [ one.a ].place;
	stock::vector3 anchor = pose_point ( from, one.local_anchor_a );
	stock::vector3 axis = stock::rotate ( from.rotation * one.frame_a, { 0.0f, 0.0f, 1.0f } );
	bool held [ 2 ] = { false, link.far < 0 };
	float weight [ 2 ] = { };
	float mass [ 2 ] = { };
	float lever [ 2 ] = { };

	room.beyond.fill ( of.bodies, 0 );

	if ( link.far >= 0 )
		room.beyond [ link.far - of.first_body ] = 1;

	for ( int32_t l = of.first_link; l < of.first_link + of.links; l++ ) {

		const exact_link& other = room.links [ l ];
		uint8_t side = room.beyond [ other.near - of.first_body ];

		if ( l == at )
			continue;

		if ( other.far < 0 )
			held [ side ] = true;
		else
			room.beyond [ other.far - of.first_body ] = side;

	}

	for ( int32_t b = 0; b < of.bodies; b++ ) {

		const body& each = in.bodies [ in.room.motions [ room.bodies [ of.first_body + b ].motion ].body ];
		uint8_t side = room.beyond [ b ];
		stock::vector3 arm = bodies_center ( each, block ) - anchor;
		stock::vector3 pull = space_pull ( in, each.frame, bodies_center ( each, { } ), each.gravity_scale ) * each.mass;
		stock::vector3 inside = stock::rotate ( stock::conjugate ( each.place.rotation ), axis );
		stock::matrix3 inertia;

		mass [ side ] += each.mass;

		if ( one.kind == joint_kind::SLIDER ) {

			weight [ side ] += each.mass;
			lever [ side ] += stock::dot ( axis, pull );

			continue;

		}

		if ( !stock::invert ( each.inverse_inertia, inertia ) )
			inertia = stock::diagonal ( { 0.0f, 0.0f, 0.0f } );

		weight [ side ] += stock::dot ( inside, inertia * inside ) + each.mass * stock::length_squared ( stock::cross ( arm, axis ) );
		lever [ side ] += stock::dot ( axis, stock::cross ( arm, pull ) );

	}

	float ease = 0.0f;

	for ( int32_t side = 0; side < 2; side++ )
		if ( !held [ side ] && weight [ side ] > 0.0f )
			ease += 1.0f / weight [ side ];

	int32_t carried = held [ 1 ] || ( !held [ 0 ] && mass [ 0 ] < mass [ 1 ] ) ? 0 : 1;
	bool second = link.flipped == ( carried == 1 );
	float rate = 2.0f * stock::pi_float * one.drive.hertz;

	one.drive_stiff = ease > 0.0f ? rate * rate / ease : 0.0f;
	one.drive_ease = ease > 0.0f ? 2.0f * one.drive.damping * rate / ease : 0.0f;
	one.drive_lift = one.drive.lifts ? ( second ? -lever [ carried ] : lever [ carried ] ) : 0.0f;

}

void physics::exact_pull ( space& in, const exact_group& of, float step ) {

	exact_room& room = in.room.exact;

	for ( int32_t l = of.first_link; l < of.first_link + of.links; l++ ) {

		const exact_link& link = room.links [ l ];
		const joint& one = in.joints [ link.joint ];
		joint_frame now = joints_frame ( one, in.room.motions );
		const stock::vector3 arms [ 2 ] = { now.anchor_a, now.anchor_b };
		const int32_t ends [ 2 ] = { link.flipped ? link.near : link.far, link.flipped ? link.far : link.near };
		stock::vector3 impulse = one.linear_impulse + exact_along ( now ) * one.axial_impulse;

		for ( int32_t e = 0; one.kind != joint_kind::FIXED && e < 2; e++ ) {

			float size = stock::length ( arms [ e ] );
			float pull = stock::dot ( impulse, arms [ e ] ) * ( e == 0 ? -step : step );

			if ( ends [ e ] < 0 || !( pull > 0.0f ) || !( size > FRAMES_TINY ) )
				continue;

			stock::vector3 way = arms [ e ] / size;
			exact_body& body = room.bodies [ ends [ e ] ];

			body.pull += pull;
			body.stiff = body.stiff + stock::diagonal ( stock::vector3 { pull, pull, pull } ) - stock::outer ( way * pull, way );

		}

	}

}

void physics::exact_solve ( space& in, const exact_group& of, float step, bool use_bias ) {

	exact_room& room = in.room.exact;
	stock::list < motion >& motions = in.room.motions;

	for ( int32_t l = of.first_link; l < of.first_link + of.links; l++ ) {

		joint& one = in.joints [ room.links [ l ].joint ];

		one.drive_full = false;
		one.stop_left = false;
		one.stop = 0;

		if ( !exact_turns_or_slides ( one ) || ( one.lower_impulse == 0.0f && one.upper_impulse == 0.0f ) )
			continue;

		exact_axis_give ( one, joints_frame ( one, motions ), one.upper_impulse - one.lower_impulse, motions [ one.motion_a ], motions [ one.motion_b ] );
		one.lower_impulse = 0.0f;
		one.upper_impulse = 0.0f;

	}

	do {

		exact_fold_all ( in, of, step, use_bias );
		exact_spread ( in, of );

		for ( int32_t l = of.first_link; l < of.first_link + of.links; l++ ) {

			const exact_link& link = room.links [ l ];
			joint& one = in.joints [ link.joint ];

			exact_give ( one, joints_frame ( one, motions ), link.push, motions [ one.motion_a ], motions [ one.motion_b ] );

		}

	} while ( exact_unsettled ( in, of, step ) );

	for ( int32_t b = of.first_body; b < of.first_body + of.bodies; b++ ) {

		const exact_body& body = room.bodies [ b ];

		if ( body.steadied )
			motions [ body.motion ].angular_velocity = body.keep * motions [ body.motion ].angular_velocity;

	}

}

void physics::exact_fold_all ( space& in, const exact_group& of, float step, bool use_bias ) {

	exact_room& room = in.room.exact;
	const stock::list < motion >& motions = in.room.motions;

	for ( int32_t b = of.first_body; b < of.first_body + of.bodies; b++ ) {

		int32_t motion = room.bodies [ b ].motion;

		room.bodies [ b ] = exact_body ( );
		room.bodies [ b ].motion = motion;

	}

	if ( use_bias )
		exact_pull ( in, of, step );

	for ( int32_t b = of.first_body; b < of.first_body + of.bodies; b++ )
		exact_body_ready ( motions [ room.bodies [ b ].motion ], room.bodies [ b ] );

	for ( int32_t l = of.first_link + of.links - 1; l >= of.first_link; l-- ) {

		exact_link& link = room.links [ l ];
		const joint& one = in.joints [ link.joint ];

		exact_rows ( one, joints_frame ( one, motions ), motions [ one.motion_a ], motions [ one.motion_b ], step, use_bias, link );
		exact_fold ( link, room.bodies [ link.near ], link.far < 0 ? nullptr : &room.bodies [ link.far ] );

	}

}

void physics::exact_spread ( space& in, const exact_group& of ) {

	exact_room& room = in.room.exact;

	for ( int32_t l = of.first_link; l < of.first_link + of.links; l++ ) {

		exact_link& link = room.links [ l ];
		exact_body& near = room.bodies [ link.near ];
		double asked [ EXACT_ROWS ] = { };

		for ( double& each : link.push )
			each = 0.0;

		for ( int32_t r = 0; r < link.rows; r++ ) {

			asked [ r ] = link.wanted [ r ];

			for ( int32_t k = 0; k < 6; k++ )
				asked [ r ] += link.reach [ r ] [ k ] * near.pushed [ k ];

		}

		for ( int32_t r = 0; r < link.rows; r++ )
			for ( int32_t c = 0; c < link.rows; c++ )
				link.push [ r ] -= link.inverse [ r ] [ c ] * asked [ c ];

		for ( int32_t r = 0; r < link.rows; r++ ) {

			for ( int32_t k = 0; k < 6; k++ ) {

				near.pushed [ k ] += link.sides [ link.flipped ? 0 : 1 ] [ r ] [ k ] * link.push [ r ];

				if ( link.far >= 0 )
					room.bodies [ link.far ].pushed [ k ] += link.sides [ link.flipped ? 1 : 0 ] [ r ] [ k ] * link.push [ r ];

			}

		}

	}

}

bool physics::exact_unsettled ( space& in, const exact_group& of, float step ) {

	stock::list < motion >& motions = in.room.motions;
	bool found = false;

	for ( int32_t l = of.first_link; l < of.first_link + of.links; l++ ) {

		joint& one = in.joints [ in.room.exact.links [ l ].joint ];

		if ( exact_turns_or_slides ( one ) && exact_axis_unsettled ( one, joints_frame ( one, motions ), motions [ one.motion_a ], motions [ one.motion_b ], step ) )
			found = true;

	}

	return found;

}

bool physics::exact_axis_unsettled ( joint& one, const joint_frame& now, motion& a, motion& b, float step ) {

	float most = joints_drive_most ( one ) * step;
	float pushed = stock::clamp ( one.motor_impulse, -most, most );
	float place = exact_axis_place ( one, now );
	bool found = false;

	if ( pushed != one.motor_impulse ) {

		exact_axis_give ( one, now, pushed - one.motor_impulse, a, b );
		one.motor_impulse = pushed;
		one.drive_full = true;
		found = true;

	}

	if ( one.lower_impulse < 0.0f || one.upper_impulse < 0.0f ) {

		exact_axis_give ( one, now, one.upper_impulse - one.lower_impulse, a, b );
		one.lower_impulse = 0.0f;
		one.upper_impulse = 0.0f;
		one.stop_left = true;
		one.stop = 0;
		found = true;

	}

	if ( !one.limit || one.stop != 0 || one.stop_left )
		return found;

	float next = place + exact_axis_rate ( one, now, a, b ) * step;

	if ( next < one.lower - EXACT_STOP )
		one.stop = -1;
	else if ( next > one.upper + EXACT_STOP )
		one.stop = 1;

	return found || one.stop != 0;

}

void physics::exact_axis_give ( const joint& one, const joint_frame& now, float impulse, motion& a, motion& b ) {

	if ( one.kind == joint_kind::HINGE )
		joints_turn ( a, b, now.axis * impulse );
	else
		bodies_apply ( a, b, now.apart + now.anchor_a, now.anchor_b, now.axis * impulse, { } );

}

float physics::exact_axis_rate ( const joint& one, const joint_frame& now, const motion& a, const motion& b ) {

	if ( one.kind == joint_kind::HINGE )
		return stock::dot ( now.axis, b.angular_velocity - a.angular_velocity );

	return stock::dot ( now.axis, bodies_point_velocity ( b, now.anchor_b ) - bodies_point_velocity ( a, now.apart + now.anchor_a ) );

}

float physics::exact_axis_place ( const joint& one, const joint_frame& now ) {

	return one.kind == joint_kind::HINGE ? joints_twist ( now.frame_a, now.frame_b ) : stock::dot ( now.axis, now.apart );

}

void physics::exact_axis_keep ( joint& one, float impulse ) {

	if ( one.stop < 0 )
		one.lower_impulse += impulse;
	else if ( one.stop > 0 )
		one.upper_impulse -= impulse;
	else
		one.motor_impulse += impulse;

}

bool physics::exact_turns_or_slides ( const joint& one ) {

	return one.kind == joint_kind::HINGE || one.kind == joint_kind::SLIDER;

}

void physics::exact_settle ( space& in, const exact_group& of ) {

	exact_room& room = in.room.exact;
	int32_t held = -1;
	bool settles = false;

	for ( int32_t l = of.first_link; l < of.first_link + of.links; l++ ) {

		const exact_link& link = room.links [ l ];

		settles = settles || in.joints [ link.joint ].settled;

		if ( held < 0 && link.near == of.first_body && link.far < 0 )
			held = l;

	}

	if ( !settles )
		return;

	stock::vector3 before;
	stock::vector3 after;
	float mass = 0.0f;

	auto moment = [ & ] ( ) {

		stock::vector3 sum;

		for ( int32_t b = of.first_body; b < of.first_body + of.bodies; b++ )
			sum = sum + in.room.motions [ room.bodies [ b ].motion ].delta_position * in.bodies [ in.room.motions [ room.bodies [ b ].motion ].body ].mass;

		return sum;

	};

	if ( held >= 0 )
		exact_settle_link ( in, room.links [ held ] );
	else
		before = moment ( );

	for ( int32_t l = of.first_link; l < of.first_link + of.links; l++ )
		if ( room.links [ l ].far >= 0 )
			exact_settle_link ( in, room.links [ l ] );

	if ( held >= 0 )
		return;

	after = moment ( );

	for ( int32_t b = of.first_body; b < of.first_body + of.bodies; b++ )
		mass += in.bodies [ in.room.motions [ room.bodies [ b ].motion ].body ].mass;

	if ( !( mass > 0.0f ) )
		return;

	for ( int32_t b = of.first_body; b < of.first_body + of.bodies; b++ ) {

		motion& one = in.room.motions [ room.bodies [ b ].motion ];

		one.delta_position = one.delta_position + ( before - after ) / mass;

	}

}

void physics::exact_settle_link ( space& in, const exact_link& link ) {

	stock::list < motion >& motions = in.room.motions;
	const joint& one = in.joints [ link.joint ];

	if ( !one.settled )
		return;

	bool second = link.flipped == ( link.far >= 0 );
	motion& moved = motions [ second ? one.motion_b : one.motion_a ];
	joint_frame now = joints_frame ( one, motions );
	stock::quaternion turn;

	if ( one.kind == joint_kind::HINGE )
		turn = stock::rotation_between ( stock::rotate ( now.frame_b, { 0.0f, 0.0f, 1.0f } ), now.axis );
	else if ( one.kind == joint_kind::FIXED || one.kind == joint_kind::SLIDER )
		turn = now.frame_a * stock::conjugate ( now.frame_b );

	moved.delta_rotation = stock::normalize ( ( second ? turn : stock::conjugate ( turn ) ) * moved.delta_rotation );
	now = joints_frame ( one, motions );

	stock::vector3 gap = now.apart;

	if ( one.kind == joint_kind::SLIDER )
		gap = gap - now.axis * stock::dot ( now.axis, gap );
	else if ( one.kind == joint_kind::DISTANCE )
		gap = gap - exact_along ( now ) * one.length;

	moved.delta_position = second ? moved.delta_position - gap : moved.delta_position + gap;

}

void physics::exact_body_ready ( const motion& from, exact_body& out ) {

	float ease = exact_turn_ease ( from );
	float held = exact_steady ( out.pull, ease );
	stock::matrix3 turns = from.inverse_inertia;

	if ( held > 0.0f && stock::invert ( stock::diagonal ( stock::vector3 { 1.0f, 1.0f, 1.0f } ) + from.inverse_inertia * out.stiff * ( held / out.pull ), out.keep ) ) {

		stock::vector3 change = out.keep * from.angular_velocity - from.angular_velocity;

		out.steadied = true;
		out.moved [ 3 ] = static_cast < double > ( change.x );
		out.moved [ 4 ] = static_cast < double > ( change.y );
		out.moved [ 5 ] = static_cast < double > ( change.z );
		turns = out.keep * from.inverse_inertia;

	}

	const float weight [ 3 ] = { from.inverse_mass.x, from.inverse_mass.y, from.inverse_mass.z };
	const float plane [ 3 ] = { from.plane.x, from.plane.y, from.plane.z };

	for ( int32_t i = 0; i < 3; i++ ) {

		const stock::vector3& column = turns.columns [ i ];
		const float turn [ 3 ] = { column.x, column.y, column.z };

		out.give [ i ] [ i ] = static_cast < double > ( weight [ i ] );

		for ( int32_t j = 0; j < 3; j++ ) {

			out.give [ i ] [ j ] -= static_cast < double > ( weight [ i ] ) * static_cast < double > ( plane [ i ] ) * static_cast < double > ( plane [ j ] );
			out.give [ 3 + j ] [ 3 + i ] = static_cast < double > ( turn [ j ] );

		}

	}

}

void physics::exact_row ( exact_link& out, float error, stock::vector3 offset_a, stock::vector3 offset_b, stock::vector3 linear, stock::vector3 angular ) {

	const stock::vector3 offsets [ 2 ] = { offset_a, offset_b };

	for ( int32_t side = 0; side < 2; side++ ) {

		double sign = side == 0 ? -1.0 : 1.0;
		stock::vector3 turn = stock::cross ( offsets [ side ], linear ) + angular;
		const float values [ 6 ] = { linear.x, linear.y, linear.z, turn.x, turn.y, turn.z };

		for ( int32_t k = 0; k < 6; k++ )
			out.sides [ side ] [ out.rows ] [ k ] = sign * static_cast < double > ( values [ k ] );

	}

	out.loose [ out.rows ] = 0.0;
	out.wanted [ out.rows++ ] = static_cast < double > ( error );

}

stock::vector3 physics::exact_along ( const joint_frame& now ) {

	float length = stock::length ( now.apart );

	return length > FRAMES_TINY ? now.apart / length : stock::vector3 { 0.0f, 1.0f, 0.0f };

}

float physics::exact_move_ease ( const motion& one ) {

	return stock::max ( one.inverse_mass.x, stock::max ( one.inverse_mass.y, one.inverse_mass.z ) );

}

float physics::exact_turn_ease ( const motion& one ) {

	return one.inverse_inertia.columns [ 0 ].x + one.inverse_inertia.columns [ 1 ].y + one.inverse_inertia.columns [ 2 ].z;

}

float physics::exact_steady ( float needed, float ease ) {

	return stock::max ( needed - EXACT_HEAVY / stock::max ( ease, FRAMES_TINY ), 0.0f );

}

void physics::exact_rows ( const joint& one, const joint_frame& now, const motion& a, const motion& b, float step, bool use_bias, exact_link& out ) {

	const stock::vector3 basis [ 3 ] = { { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } };
	stock::vector3 zero;
	stock::vector3 rate = bodies_point_velocity ( b, now.anchor_b ) - bodies_point_velocity ( a, now.anchor_a );
	stock::vector3 spin = b.angular_velocity - a.angular_velocity;
	float pull = use_bias ? one.soft.bias_rate : 0.0f;

	out.rows = 0;

	if ( one.kind == joint_kind::DISTANCE ) {

		stock::vector3 unit = exact_along ( now );
		float needed = stock::max ( -one.axial_impulse, 0.0f ) * step / stock::max ( one.length, FRAMES_TINY );
		float steady = use_bias ? exact_steady ( needed, stock::max ( exact_move_ease ( a ), exact_move_ease ( b ) ) ) : 0.0f;

		exact_row ( out, stock::dot ( unit, rate ) + pull * ( stock::length ( now.apart ) - one.length ), now.anchor_a, now.anchor_b, unit, zero );

		if ( !( steady > 0.0f ) )
			return;

		stock::vector3 across = stock::any_perpendicular ( unit );
		const stock::vector3 ways [ 2 ] = { across, stock::cross ( unit, across ) };

		for ( stock::vector3 way : ways ) {

			exact_row ( out, stock::dot ( way, rate ), now.anchor_a, now.anchor_b, way, zero );
			out.loose [ out.rows - 1 ] = 1.0 / static_cast < double > ( steady );

		}

		return;

	}

	if ( one.kind == joint_kind::SLIDER ) {

		exact_slide ( one, now, a, b, pull, out );
		exact_axis ( one, now, a, b, step, use_bias, out );

		return;

	}

	for ( stock::vector3 way : basis )
		exact_row ( out, stock::dot ( way, rate + now.apart * pull ), now.anchor_a, now.anchor_b, way, zero );

	if ( one.kind == joint_kind::BALL && one.bend > 0.0f ) {

		stock::vector3 off = joints_turned ( now );
		float stiff = step * one.bend + one.bend_damping;

		for ( stock::vector3 way : basis ) {

			exact_row ( out, stock::dot ( way, spin + off * ( one.bend / stiff ) + one.angular_impulse / ( step * stiff ) ), zero, zero, zero, way );
			out.loose [ out.rows - 1 ] = 1.0 / static_cast < double > ( step * stiff );

		}

	}

	if ( one.kind == joint_kind::HINGE ) {

		stock::vector3 off = joints_lean ( now );

		for ( stock::vector3 way : now.side )
			exact_row ( out, stock::dot ( way, spin + off * pull ), zero, zero, zero, way );

		exact_axis ( one, now, a, b, step, use_bias, out );

	}

	if ( one.kind == joint_kind::FIXED ) {

		stock::vector3 off = joints_turned ( now );

		for ( stock::vector3 way : basis )
			exact_row ( out, stock::dot ( way, spin + off * pull ), zero, zero, zero, way );

	}

}

void physics::exact_slide ( const joint& one, const joint_frame& now, const motion& a, const motion& b, float pull, exact_link& out ) {

	const stock::vector3 basis [ 3 ] = { { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } };
	stock::vector3 zero;
	stock::vector3 arm = now.apart + now.anchor_a;
	stock::vector3 rate = bodies_point_velocity ( b, now.anchor_b ) - bodies_point_velocity ( a, arm );
	stock::vector3 spin = b.angular_velocity - a.angular_velocity;
	stock::vector3 off = joints_turned ( now );

	for ( stock::vector3 way : now.side )
		exact_row ( out, stock::dot ( way, rate + now.apart * pull ), arm, now.anchor_b, way, zero );

	for ( stock::vector3 way : basis )
		exact_row ( out, stock::dot ( way, spin + off * pull ), zero, zero, zero, way );

}

void physics::exact_axis ( const joint& one, const joint_frame& now, const motion& a, const motion& b, float step, bool use_bias, exact_link& out ) {

	stock::vector3 zero;
	float error = exact_axis_rate ( one, now, a, b );
	float stiff = step * one.drive_stiff + one.drive_ease;

	if ( one.stop != 0 ) {

		float past = exact_axis_place ( one, now ) - ( one.stop < 0 ? one.lower : one.upper );
		bool inside = one.stop < 0 ? past > 0.0f : past < 0.0f;

		error += inside ? past / step : use_bias ? past * one.soft.bias_rate : 0.0f;

	} else if ( one.drive_full || !( one.drive.on ? stiff > 0.0f : one.motor ) )
		return;
	else if ( one.drive.on )
		error += ( one.drive_stiff * joints_drive_off ( one, now ) - one.drive_lift + one.motor_impulse / step ) / stiff;
	else
		error -= one.motor_speed;

	if ( one.kind == joint_kind::HINGE )
		exact_row ( out, error, zero, zero, zero, now.axis );
	else
		exact_row ( out, error, now.apart + now.anchor_a, now.anchor_b, now.axis, zero );

	if ( one.stop == 0 && one.drive.on )
		out.loose [ EXACT_AXIS ] = 1.0 / static_cast < double > ( step * stiff );

}

void physics::exact_fold ( exact_link& link, exact_body& near, const exact_body* far ) {

	const double ( &ours ) [ EXACT_ROWS ] [ 6 ] = link.sides [ link.flipped ? 0 : 1 ];
	const double ( &theirs ) [ EXACT_ROWS ] [ 6 ] = link.sides [ link.flipped ? 1 : 0 ];
	double push [ EXACT_ROWS ] = { };
	double pull [ EXACT_ROWS ] [ 6 ] = { };

	auto through = [ & ] ( const exact_body& body, const double ( &rows ) [ EXACT_ROWS ] [ 6 ], double ( &out ) [ EXACT_ROWS ] [ 6 ] ) {

		for ( int32_t r = 0; r < link.rows; r++ ) {

			for ( int32_t k = 0; k < 6; k++ ) {

				out [ r ] [ k ] = 0.0;

				for ( int32_t m = 0; m < 6; m++ )
					out [ r ] [ k ] += rows [ r ] [ m ] * body.give [ m ] [ k ];

			}

		}

	};

	auto join = [ & ] ( const exact_body& body, const double ( &rows ) [ EXACT_ROWS ] [ 6 ], const double ( &reach ) [ EXACT_ROWS ] [ 6 ] ) {

		for ( int32_t r = 0; r < link.rows; r++ ) {

			for ( int32_t k = 0; k < 6; k++ )
				link.wanted [ r ] += rows [ r ] [ k ] * body.moved [ k ];

			for ( int32_t c = 0; c < link.rows; c++ )
				for ( int32_t k = 0; k < 6; k++ )
					link.inverse [ r ] [ c ] += reach [ r ] [ k ] * rows [ c ] [ k ];

		}

	};

	for ( int32_t r = 0; r < link.rows; r++ )
		for ( int32_t c = 0; c < link.rows; c++ )
			link.inverse [ r ] [ c ] = 0.0;

	through ( near, ours, link.reach );
	join ( near, ours, link.reach );

	if ( far ) {

		through ( *far, theirs, pull );
		join ( *far, theirs, pull );

	}

	double most = 0.0;

	for ( int32_t r = 0; r < link.rows; r++ )
		most = link.inverse [ r ] [ r ] > most ? link.inverse [ r ] [ r ] : most;

	for ( int32_t r = 0; r < link.rows; r++ ) {

		link.inverse [ r ] [ r ] += link.loose [ r ];

		if ( link.inverse [ r ] [ r ] > most * EXACT_GIVE )
			continue;

		link.wanted [ r ] = 0.0;

		for ( int32_t k = 0; k < 6; k++ )
			link.reach [ r ] [ k ] = 0.0;

		for ( int32_t c = 0; c < link.rows; c++ ) {

			link.inverse [ r ] [ c ] = 0.0;
			link.inverse [ c ] [ r ] = 0.0;

		}

	}

	exact_invert ( link.inverse, link.rows );

	for ( int32_t r = 0; r < link.rows; r++ )
		for ( int32_t c = 0; c < link.rows; c++ )
			push [ r ] -= link.inverse [ r ] [ c ] * link.wanted [ c ];

	for ( int32_t k = 0; k < 6; k++ ) {

		double along [ EXACT_ROWS ] = { };

		for ( int32_t r = 0; r < link.rows; r++ ) {

			near.moved [ k ] += link.reach [ r ] [ k ] * push [ r ];

			for ( int32_t c = 0; c < link.rows; c++ )
				along [ r ] += link.inverse [ r ] [ c ] * link.reach [ c ] [ k ];

		}

		for ( int32_t m = 0; m < 6; m++ )
			for ( int32_t r = 0; r < link.rows; r++ )
				near.give [ m ] [ k ] -= link.reach [ r ] [ m ] * along [ r ];

	}

}

void physics::exact_invert ( double ( &m ) [ EXACT_ROWS ] [ EXACT_ROWS ], int32_t rows ) {

	double most = 0.0;

	for ( int32_t i = 0; i < rows; i++ )
		most = m [ i ] [ i ] > most ? m [ i ] [ i ] : most;

	for ( int32_t p = 0; p < rows; p++ ) {

		double pivot = m [ p ] [ p ] + most * EXACT_GIVE;

		if ( !( pivot > most * EXACT_GIVE * 0.5 ) ) {

			for ( int32_t i = 0; i < rows; i++ ) {

				m [ p ] [ i ] = 0.0;
				m [ i ] [ p ] = 0.0;

			}

			continue;

		}

		for ( int32_t i = 0; i < rows; i++ )
			for ( int32_t j = 0; j < rows; j++ )
				if ( i != p && j != p )
					m [ i ] [ j ] -= m [ i ] [ p ] * m [ p ] [ j ] / pivot;

		for ( int32_t i = 0; i < rows; i++ ) {

			if ( i == p )
				continue;

			m [ p ] [ i ] = m [ p ] [ i ] / pivot;
			m [ i ] [ p ] = -m [ i ] [ p ] / pivot;

		}

		m [ p ] [ p ] = 1.0 / pivot;

	}

}

void physics::exact_give ( joint& one, const joint_frame& now, const double* push, motion& a, motion& b ) {

	const stock::vector3 first = { static_cast < float > ( push [ 0 ] ), static_cast < float > ( push [ 1 ] ), static_cast < float > ( push [ 2 ] ) };
	const stock::vector3 second = { static_cast < float > ( push [ 3 ] ), static_cast < float > ( push [ 4 ] ), static_cast < float > ( push [ 5 ] ) };
	stock::vector3 arm = now.anchor_a;
	stock::vector3 linear = first;
	stock::vector3 angular = second;

	switch ( one.kind ) {

		case joint_kind::DISTANCE: {

			stock::vector3 unit = exact_along ( now );
			stock::vector3 across = stock::any_perpendicular ( unit );

			linear = unit * first.x + across * first.y + stock::cross ( unit, across ) * first.z;
			one.axial_impulse += first.x;

			break;

		}

		case joint_kind::HINGE:

			angular = now.side [ 0 ] * second.x + now.side [ 1 ] * second.y + now.axis * second.z;
			exact_axis_keep ( one, second.z );
			one.side_impulse [ 0 ] += second.x;
			one.side_impulse [ 1 ] += second.y;

			break;

		case joint_kind::SLIDER:

			arm = now.apart + now.anchor_a;
			linear = now.side [ 0 ] * first.x + now.side [ 1 ] * first.y + now.axis * second.z;
			angular = { first.z, second.x, second.y };
			one.side_impulse [ 0 ] += first.x;
			one.side_impulse [ 1 ] += first.y;
			one.angular_impulse = one.angular_impulse + angular;
			exact_axis_keep ( one, second.z );

			break;

		case joint_kind::BALL:
		case joint_kind::FIXED:

			one.angular_impulse = one.angular_impulse + angular;

			break;

		default:

			break;

	}

	if ( one.kind != joint_kind::DISTANCE && one.kind != joint_kind::SLIDER )
		one.linear_impulse = one.linear_impulse + linear;

	bodies_apply ( a, b, arm, now.anchor_b, linear, angular );

}