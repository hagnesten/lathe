#include "physics/moving/walking/walking.h"
#include "physics/collision/tracing/tracing.h"
#include "physics/dynamics/pieces/pieces.h"
#include "physics/dynamics/surfaces/surfaces.h"
#include "stock/math/scalar/scalar.h"

physics::shape physics::walking_shape ( const walk_settings& how, bool crouched, double lifted ) {

	double tall = ( crouched ? how.crouch_height : how.height ) - lifted;
	shape made;

	made.kind = shape_kind::CAPSULE;
	made.radius = static_cast < float > ( how.radius );
	made.half_height = static_cast < float > ( stock::max ( tall * 0.5 - how.radius, 0.0 ) );
	made.offset.position = { 0.0f, static_cast < float > ( lifted ) + made.half_height + made.radius, 0.0f };

	return made;

}

void physics::walking_step ( space& in, const walk_settings& how, const walk_order* orders, int32_t count, double step, walk_state& state, stock::list < walk_event >& events ) {

	walk_run run = { in, how, state, events };

	walking_ride ( in, state );
	walking_clear ( in, how, state );

	for ( int32_t i = 0; i < count; i++ ) {

		walking_until ( run, orders [ i ].time > run.time ? stock::min ( orders [ i ].time, step ) : run.time );
		walking_order ( run, orders [ i ] );

	}

	walking_until ( run, step );
	walking_hold ( in, state );

}

void physics::walking_order ( walk_run& run, const walk_order& now ) {

	run.order = now;
	run.how.filter.one_way = now.drop ? one_way_rule::IGNORE : one_way_rule::OBEY;

	if ( now.crouch )
		run.state.crouched = true;
	else if ( run.state.crouched && walking_fits ( run.in, run.how, false, run.state.place ) )
		run.state.crouched = false;

	if ( !now.jump )
		return;

	run.state.jump_asked = 0.0;
	walking_jump ( run );

}

void physics::walking_until ( walk_run& run, double end ) {

	for ( int32_t piece = 0; piece < WALKING_PIECES && end - run.time > WALKING_MOMENT; piece++ ) {

		if ( run.state.grounded )
			walking_ground ( run, end - run.time );
		else
			walking_air ( run, end - run.time );

	}

	run.time = end;

}

double physics::walking_wish ( const walk_run& run, double most, arc& out ) {

	walk_state& state = run.state;
	const walk_settings& how = run.how;
	stock::vector3d wish = { run.order.wish.x, 0.0, run.order.wish.z };
	double size = stock::length ( wish );
	double speed = state.grounded && state.crouched ? how.crouch_speed : how.speed;
	stock::vector3d target = walking_along ( run, wish * ( speed / stock::max ( size, 1.0 ) ) );
	stock::vector3d off = walking_along ( run, { target.x - state.velocity.x, 0.0, target.z - state.velocity.z } );
	double rate = !state.grounded ? ( size > 0.0 ? how.air_quicken : 0.0 ) : size > 0.0 ? how.quicken : how.slow;

	off.y = 0.0;

	double far = stock::length ( off );

	out.from = state.place;
	out.pull = { 0.0, state.grounded ? 0.0 : -how.gravity, 0.0 };

	if ( rate > 0.0 && far < WALKING_STILL ) {

		state.velocity.x += off.x;
		state.velocity.z += off.z;

	}

	out.velocity = state.velocity;

	if ( !( rate > 0.0 ) || far < WALKING_STILL )
		return most;

	out.pull = out.pull + off * ( rate / far );

	return stock::min ( far / rate, most );

}

void physics::walking_ground ( walk_run& run, double left ) {

	walk_state& state = run.state;
	arc path;
	arc_hit wall;
	double time = walking_wish ( run, left, path );
	stock::vector3d belt = walking_along ( run, walking_belt ( run.in, run.how, state, time ) );

	path.velocity = path.velocity + belt;
	time = walking_reach ( path, time, run.plane_count > 0 ? run.hold : WALKING_REACH );
	path.time = time;

	if ( arcs_cast ( run.in, path, walking_shape ( run.how, state.crouched, run.how.step ), nullptr, { }, run.how.filter, wall ) )
		time = wall.time;

	walk_footing below = walking_footing ( run.in, run.how, arcs_place ( path, time ) );
	bool steep = !below.found && below.body != SPACE_NONE && below.height > state.place.y;

	if ( !below.found ) {

		double low = 0.0;
		double high = time;
		stock::vector3 normal = below.normal;

		for ( int32_t i = 0; i < WALKING_HALVINGS; i++ ) {

			double middle = ( low + high ) * 0.5;
			walk_footing there = walking_footing ( run.in, run.how, arcs_place ( path, middle ) );

			if ( there.found )
				low = middle;
			else
				high = middle;

		}

		wall.hit = steep;
		time = steep ? low : high;

		if ( steep ) {

			below = walking_footing ( run.in, run.how, arcs_place ( path, low ) );
			wall.normal = normal;
			wall.point = below.point;
			wall.key = below.found ? run.in.bodies [ below.body ].key : 0;

		}

	}

	state.place = arcs_place ( path, time );
	state.velocity = arcs_velocity ( path, time ) - belt;
	state.jump_asked += time;
	run.time += time;

	if ( !below.found && !steep ) {

		run.events.push ( { walk_happening::LEFT, run.time, state.stands_on, stock::rough ( state.place ), state.ground, 0.0 } );
		walking_leave ( run );

		return;

	}

	if ( below.found ) {

		state.place.y = below.height;
		state.ground = below.normal;
		state.stands_on = run.in.bodies [ below.body ].key;

	}

	if ( wall.hit )
		walking_meet ( run, stock::normalize ( stock::vector3d { wall.normal.x, 0.0, wall.normal.z } ), wall.key, wall.point );
	else
		walking_slide ( run, stock::length ( state.place - path.from ) );

}

void physics::walking_air ( walk_run& run, double left ) {

	walk_state& state = run.state;
	arc path;
	arc_hit met;
	double time = walking_wish ( run, left, path );

	path.pull = walking_along ( run, path.pull );

	if ( run.plane_count > 0 )
		time = walking_reach ( path, time, run.hold );

	path.time = time;

	if ( arcs_cast ( run.in, path, walking_shape ( run.how, state.crouched, 0.0 ), nullptr, { }, run.how.filter, met ) )
		time = met.time;

	if ( met.hit && met.normal.y > WALKING_UPWARD && walking_land ( run, path, left, time ) )
		return;

	if ( time >= left )
		met.hit = false;

	state.place = arcs_place ( path, time );
	state.velocity = arcs_velocity ( path, time );
	state.in_air += time;
	state.jump_asked += time;
	run.time += time;

	if ( met.hit )
		walking_meet ( run, stock::precise ( met.normal ), met.key, met.point );
	else
		walking_slide ( run, stock::length ( state.place - path.from ) );

}

bool physics::walking_land ( walk_run& run, const arc& path, double left, double& time ) {

	walk_state& state = run.state;
	stock::vector3d place = arcs_place ( path, time );
	stock::vector3d velocity = arcs_velocity ( path, time );
	walk_footing below = walking_footing ( run.in, run.how, place );

	if ( !below.found || velocity.y > 0.0 )
		return false;

	double gap = 0.0;

	if ( place.y > below.height && arcs_reach ( place.y - below.height, -velocity.y, -path.pull.y, gap ) && gap < ARCS_SKIN ) {

		if ( time + gap >= left ) {

			time = left;

			return false;

		}

		time += gap;
		place = arcs_place ( path, time );
		velocity = arcs_velocity ( path, time );

	}

	place.y = below.height;

	if ( !walking_fits ( run.in, run.how, state.crouched, place ) )
		return false;

	run.time += time;
	state.place = place;
	state.ground = below.normal;
	state.stands_on = run.in.bodies [ below.body ].key;
	state.velocity = velocity - walking_carried ( run.in, run.how, state );
	run.events.push ( { walk_happening::LANDED, run.time, state.stands_on, below.point, below.normal, -state.velocity.y } );
	state.velocity.y = 0.0;
	state.grounded = true;
	state.jumped = false;
	state.in_air = 0.0;
	state.jump_asked += time;
	run.plane_count = 0;

	if ( state.jump_asked <= run.how.early_jump )
		walking_jump ( run );

	return true;

}

void physics::walking_leave ( walk_run& run ) {

	walk_state& state = run.state;

	state.velocity = state.velocity + walking_carried ( run.in, run.how, state );
	state.grounded = false;
	state.in_air = 0.0;
	state.stands_on = 0;
	run.plane_count = 0;

}

void physics::walking_jump ( walk_run& run ) {

	walk_state& state = run.state;

	if ( !state.grounded && ( state.jumped || state.in_air > run.how.late_jump ) )
		return;

	if ( state.grounded )
		walking_leave ( run );

	state.velocity.y = stock::max ( state.velocity.y, 0.0 ) + stock::sqrt ( 2.0 * run.how.gravity * run.how.jump_height );
	state.jumped = true;
	state.jump_asked = WALKING_NEVER;
	run.events.push ( { walk_happening::JUMPED, run.time, 0, stock::rough ( state.place ), state.ground, state.velocity.y } );

}

void physics::walking_meet ( walk_run& run, stock::vector3d normal, uint64_t key, stock::vector3 point ) {

	walk_state& state = run.state;
	double into = -stock::dot ( state.velocity, normal );

	if ( run.plane_count < WALKING_PLANES )
		run.planes [ run.plane_count++ ] = normal;

	run.slid = 0.0;
	run.hold = stock::length ( normal - run.last ) < WALKING_SAME ? WALKING_SLIDE : WALKING_ROUND;
	run.last = normal;
	state.velocity = walking_along ( run, state.velocity );

	if ( into > WALKING_BUMP )
		run.events.push ( { walk_happening::BUMPED, run.time, key, point, stock::rough ( normal ), into } );

}

double physics::walking_reach ( const arc& path, double time, double most ) {

	double fastest = stock::max ( stock::length ( path.velocity ), stock::length ( arcs_velocity ( path, time ) ) );

	return stock::min ( time, most / stock::max ( fastest, WALKING_STILL ) );

}

void physics::walking_slide ( walk_run& run, double far ) {

	run.slid += far;

	if ( run.slid < run.hold * 0.99 )
		return;

	run.plane_count = 0;
	run.slid = 0.0;

}

stock::vector3d physics::walking_along ( const walk_run& run, stock::vector3d way ) {

	for ( int32_t i = 0; i < run.plane_count; i++ ) {

		double into = stock::dot ( way, run.planes [ i ] );

		if ( into >= 0.0 )
			continue;

		way = way - run.planes [ i ] * into;

		for ( int32_t j = 0; j < i; j++ ) {

			if ( stock::dot ( way, run.planes [ j ] ) >= -WALKING_STILL )
				continue;

			stock::vector3d crease = stock::cross ( run.planes [ i ], run.planes [ j ] );
			double size = stock::length ( crease );

			if ( size < WALKING_STILL )
				return { };

			crease = crease * ( 1.0 / size );
			way = crease * stock::dot ( way, crease );

			for ( int32_t k = 0; k < run.plane_count; k++ )
				if ( stock::dot ( way, run.planes [ k ] ) < -WALKING_STILL )
					return { };

			return way;

		}

	}

	return way;

}

physics::walk_footing physics::walking_footing ( const space& in, const walk_settings& how, stock::vector3d place ) {

	walk_footing made;
	query_hit hit;
	query_hit under;
	pose from;
	float radius = static_cast < float > ( how.radius * ( 1.0 - WALKING_NARROW ) );
	float step = static_cast < float > ( how.step );
	shape foot;

	foot.kind = shape_kind::SPHERE;
	foot.radius = radius;
	foot.offset.position = { 0.0f, radius, 0.0f };

	from.position = stock::rough ( place ) + stock::vector3 { 0.0f, step, 0.0f };

	if ( !queries_cast ( in, foot, nullptr, from, { 0.0f, -2.0f * step, 0.0f }, how.filter, hit ) )
		return made;

	made.body = hit.body;
	made.source = hit.source;
	made.point = hit.point;
	made.normal = hit.normal;
	made.height = static_cast < double > ( hit.point.y + ( hit.normal.y - 1.0f ) * radius );

	if ( static_cast < double > ( hit.normal.y ) >= how.slope )
		made.height += how.radius * WALKING_NARROW * ( 1.0 / static_cast < double > ( hit.normal.y ) - 1.0 );

	stock::vector3 inward = { -hit.normal.x, 0.0f, -hit.normal.z };
	float tilt = stock::length ( inward );

	if ( tilt > 0.01f ) {

		stock::vector3 above = hit.point + inward * ( 0.01f / tilt ) + stock::vector3 { 0.0f, 0.05f, 0.0f };

		if ( queries_ray ( in, above, above - stock::vector3 { 0.0f, 0.1f, 0.0f }, how.filter, under ) && stock::dot ( under.normal, hit.normal ) < 0.99f ) {

			made.normal = under.normal;
			made.height = static_cast < double > ( hit.point.y );

		}

	}

	made.found = static_cast < double > ( made.normal.y ) >= how.slope && stock::abs ( made.height - place.y ) <= how.step + ARCS_SKIN;

	return made;

}

bool physics::walking_fits ( const space& in, const walk_settings& how, bool crouched, stock::vector3d place ) {

	stock::list < int32_t > found;
	pose at;

	at.position = stock::rough ( place );

	return queries_overlap ( in, walking_shape ( how, crouched, stock::min ( how.step, how.radius ) ), nullptr, at, how.filter, found ) == 0;

}

void physics::walking_ride ( space& in, walk_state& state ) {

	const body* under = state.grounded ? space_body ( in, space_find ( in, state.stands_on ) ) : nullptr;

	if ( under && under->kind != body_kind::STATIC )
		state.place = stock::precise ( pose_point ( under->place, state.stands_at ) );

}

void physics::walking_hold ( space& in, walk_state& state ) {

	const body* under = state.grounded ? space_body ( in, space_find ( in, state.stands_on ) ) : nullptr;

	if ( under )
		state.stands_at = pose_point_back ( under->place, stock::rough ( state.place ) );

}

stock::vector3d physics::walking_belt ( space& in, const walk_settings& how, const walk_state& state, double time ) {

	const body* under = space_body ( in, space_find ( in, state.stands_on ) );
	const shape* belt = nullptr;
	int32_t count = under ? pieces_count ( in, *under ) : 0;

	for ( int32_t p = 0; p < count; p++ )
		if ( surfaces_run ( pieces_at ( in, *under, p ) ) )
			belt = &pieces_at ( in, *under, p );

	if ( belt && count > 1 ) {

		uint64_t source = walking_footing ( in, how, state.place ).source;

		belt = nullptr;

		for ( int32_t p = 0; p < count; p++ )
			if ( pieces_at ( in, *under, p ).source == source )
				belt = &pieces_at ( in, *under, p );

	}

	if ( !belt )
		return { };

	stock::vector3 rate = surfaces_rate ( *under, *belt, stock::rough ( state.place ), static_cast < float > ( time ) );

	return { rate.x, 0.0, rate.z };

}

stock::vector3d physics::walking_carried ( space& in, const walk_settings& how, const walk_state& state ) {

	const body* under = space_body ( in, space_find ( in, state.stands_on ) );
	stock::vector3d belt = walking_belt ( in, how, state, 0.0 );

	if ( !under || under->kind == body_kind::STATIC )
		return belt;

	return belt + stock::precise ( under->velocity + stock::cross ( under->angular_velocity, stock::rough ( state.place ) - under->center ) );

}

void physics::walking_clear ( const space& in, const walk_settings& how, walk_state& state ) {

	stock::list < int32_t > found;
	shape thin = walking_shape ( how, state.crouched, 0.0 );
	pose at;

	at.position = stock::rough ( state.place );
	queries_overlap ( in, thin, nullptr, at, how.filter, found );
	thin.half_height += thin.radius - WALKING_THIN;
	thin.radius = WALKING_THIN;

	for ( int32_t index : found ) {

		const body& one = in.bodies [ index ];
		stock::vector3 normal;
		stock::vector3 on_walker;
		stock::vector3 on_body;
		bool overlap = false;

		if ( one.key == state.stands_on )
			continue;

		for ( int32_t p = 0; p < pieces_count ( in, one ); p++ ) {

			at.position = stock::rough ( state.place );
			overlap = false;

			const shape& form = pieces_at ( in, one, p );
			const mesh* ground = space_mesh_of ( in, form );
			pose place = pose_multiply ( at, thin.offset );
			pose there = pose_multiply ( one.place, form.offset );
			double gap = static_cast < double > ( ground ? tracing_gap ( thin, nullptr, place, *ground, there, static_cast < float > ( how.radius ), normal, overlap ) : casting_distance ( thin, nullptr, place, form, space_hull_of ( in, form ), there, normal, on_walker, on_body, overlap ) );
			double deep = how.radius - static_cast < double > ( WALKING_THIN ) - gap;

			if ( !overlap && deep > WALKING_DEEP && stock::abs ( normal.y ) < 0.5f )
				state.place = state.place - stock::normalize ( stock::vector3d { normal.x, 0.0, normal.z } ) * deep;

		}

	}

}