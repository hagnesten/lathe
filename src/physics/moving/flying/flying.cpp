#include "physics/moving/flying/flying.h"
#include "stock/math/scalar/scalar.h"

physics::shape physics::flying_shape ( const fly_settings& how ) {

	shape made;

	made.kind = shape_kind::SPHERE;
	made.radius = static_cast < float > ( how.radius );

	return made;

}

void physics::flying_step ( const space& in, const fly_settings& how, double from, double step, fly_state& state, stock::list < fly_event >& events ) {

	double time = from;
	int32_t known = events.count ( );
	fly_settings here = how;

	here.filter.block = frames_block ( state.place );
	state.place = state.place - stock::precise ( here.filter.block );

	for ( int32_t piece = 0; piece < FLYING_PIECES && step - time > FLYING_MOMENT && !state.resting; piece++ )
		time += state.sliding ? flying_slide ( in, here, time, step - time, state, events ) : flying_free ( in, here, time, step - time, state, events );

	state.place = state.place + stock::precise ( here.filter.block );

	for ( int32_t i = known; i < events.count ( ); i++ )
		events [ i ].block = here.filter.block;

}

double physics::flying_free ( const space& in, const fly_settings& how, double time, double left, fly_state& state, stock::list < fly_event >& events ) {

	arc path = { state.place, state.velocity, how.gravity, left };
	arc_hit met;
	double took = arcs_cast ( in, path, flying_shape ( how ), nullptr, { }, how.filter, met ) ? met.time : left;

	state.place = arcs_place ( path, took );
	state.velocity = arcs_velocity ( path, took );

	if ( met.hit )
		flying_bounce ( how, met, time + took, state, events );

	return took;

}

double physics::flying_slide ( const space& in, const fly_settings& how, double time, double left, fly_state& state, stock::list < fly_event >& events ) {

	stock::vector3d normal = stock::precise ( state.ground );
	stock::vector3d pull = how.gravity;
	double press = -stock::dot ( pull, normal );
	double speed = stock::length ( state.velocity );

	if ( stock::dot ( state.velocity, normal ) > FLYING_FELT ) {

		state.sliding = false;

		return 0.0;

	}

	pull = pull + normal * press;

	if ( speed == 0.0 ) {

		if ( stock::length ( pull ) <= how.friction * press ) {

			state.resting = true;
			events.push ( { time, 0, stock::rough ( state.place - normal * how.radius ), state.ground, 0.0, true } );

		} else {

			state.velocity = pull * FLYING_MOMENT;

		}

		return 0.0;

	}

	pull = pull - state.velocity * ( how.friction * press / speed );

	double slowing = -stock::dot ( pull, state.velocity ) / speed;
	double took = stock::min ( left, FLYING_REACH / speed );
	bool stops = slowing > 0.0 && speed / slowing <= took;

	if ( stops )
		took = speed / slowing;

	arc path = { state.place, state.velocity, pull, took };
	arc_hit met;
	query_hit below;
	pose at;

	if ( arcs_cast ( in, path, flying_shape ( how ), nullptr, { }, how.filter, met ) ) {

		took = met.time;
		stops = false;

	}

	state.place = arcs_place ( path, took );
	state.velocity = stops ? stock::vector3d { } : arcs_velocity ( path, took );
	at.position = stock::rough ( state.place );

	if ( met.hit )
		flying_bounce ( how, met, time + took, state, events );
	else if ( !queries_cast ( in, flying_shape ( how ), nullptr, at, state.ground * -0.01f, how.filter, below ) )
		state.sliding = false;

	return took;

}

void physics::flying_bounce ( const fly_settings& how, const arc_hit& met, double time, fly_state& state, stock::list < fly_event >& events ) {

	stock::vector3d normal = stock::precise ( met.normal );
	double into = -stock::dot ( state.velocity, normal );
	stock::vector3d along = state.velocity + normal * into;
	double heavy = stock::length ( how.gravity );
	bool level = ( heavy > 0.0 ? -stock::dot ( how.gravity, normal ) / heavy : normal.y ) > FLYING_LEVEL;

	if ( state.sliding && into < FLYING_FELT && level ) {

		state.ground = met.normal;
		state.velocity = along;

		return;

	}

	double across = stock::length ( along );
	double back = into * how.bounce;
	double lost = stock::min ( how.friction * ( into + back ), across * FLYING_ROLLS );

	events.push ( { time, met.key, met.point, met.normal, into } );

	if ( across > 0.0 )
		along = along * ( 1.0 - lost / across );

	state.sliding = back < how.rest_speed && level;

	if ( state.sliding )
		state.ground = met.normal;

	state.velocity = state.sliding ? along : along + normal * back;

}