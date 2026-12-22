#include "physics/dynamics/exact/exact.h"
#include "physics/dynamics/axes/axes.h"
#include "physics/dynamics/space/space.h"
#include "stock/math/scalar/scalar.h"

bool physics::exact_fits ( const joint& one ) {

	switch ( one.kind ) {

		case joint_kind::BALL:
		case joint_kind::FIXED:
		case joint_kind::HINGE:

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

	for ( int32_t j : in.room.active_joints ) {

		in.joints [ j ].direct = false;

		if ( exact_fits ( in.joints [ j ] ) )
			room.waiting.push ( j );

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

	for ( int32_t l = of.first_link; l < of.first_link + of.links; l++ ) {

		const exact_link& link = room.links [ l ];
		exact_body& near = room.bodies [ link.near ];
		joint& one = in.joints [ link.joint ];
		double push [ EXACT_ROWS ] = { };
		double asked [ EXACT_ROWS ] = { };

		for ( int32_t r = 0; r < link.rows; r++ ) {

			asked [ r ] = link.wanted [ r ];

			for ( int32_t k = 0; k < 6; k++ )
				asked [ r ] += link.reach [ r ] [ k ] * near.pushed [ k ];

		}

		for ( int32_t r = 0; r < link.rows; r++ )
			for ( int32_t c = 0; c < link.rows; c++ )
				push [ r ] -= link.inverse [ r ] [ c ] * asked [ c ];

		for ( int32_t r = 0; r < link.rows; r++ ) {

			for ( int32_t k = 0; k < 6; k++ ) {

				near.pushed [ k ] += link.sides [ link.flipped ? 0 : 1 ] [ r ] [ k ] * push [ r ];

				if ( link.far >= 0 )
					room.bodies [ link.far ].pushed [ k ] += link.sides [ link.flipped ? 1 : 0 ] [ r ] [ k ] * push [ r ];

			}

		}

		exact_give ( one, joints_frame ( one, motions ), push, motions [ one.motion_a ], motions [ one.motion_b ] );

	}

	for ( int32_t b = of.first_body; b < of.first_body + of.bodies; b++ ) {

		const exact_body& body = room.bodies [ b ];

		if ( body.steadied )
			motions [ body.motion ].angular_velocity = body.keep * motions [ body.motion ].angular_velocity;

	}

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

	}

	if ( one.kind == joint_kind::FIXED ) {

		stock::vector3 off = joints_turned ( now );

		for ( stock::vector3 way : basis )
			exact_row ( out, stock::dot ( way, spin + off * pull ), zero, zero, zero, way );

	}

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

	for ( int32_t r = 0; r < link.rows; r++ )
		link.inverse [ r ] [ r ] += link.loose [ r ];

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

			angular = now.side [ 0 ] * second.x + now.side [ 1 ] * second.y;
			one.side_impulse [ 0 ] += second.x;
			one.side_impulse [ 1 ] += second.y;

			break;

		case joint_kind::BALL:
		case joint_kind::FIXED:

			one.angular_impulse = one.angular_impulse + angular;

			break;

		default:

			break;

	}

	if ( one.kind != joint_kind::DISTANCE )
		one.linear_impulse = one.linear_impulse + linear;

	bodies_apply ( a, b, now.anchor_a, now.anchor_b, linear, angular );

}