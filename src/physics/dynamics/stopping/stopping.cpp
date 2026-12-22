#include "physics/dynamics/stopping/stopping.h"
#include "physics/collision/tracing/tracing.h"
#include "physics/dynamics/touching/touching.h"
#include "stock/math/scalar/scalar.h"

void physics::stopping_run ( space& in ) {

	float farthest = 0.0f;

	for ( const motion& state : in.room.motions )
		farthest = stock::max ( farthest, stock::length_squared ( state.delta_position ) );

	if ( farthest <= STOPPING_LEAST * STOPPING_LEAST )
		return;

	farthest = stock::sqrt ( farthest );
	in.room.stops.clear ( );

	for ( int32_t index : in.order ) {

		const body& one = in.bodies [ index ];

		if ( one.motion == BODIES_FIXED || one.kind != body_kind::DYNAMIC || !one.has_shape || one.collider.sensor )
			continue;

		float gone = stock::length_squared ( in.room.motions [ one.motion ].delta_position );

		if ( gone <= STOPPING_LEAST * STOPPING_LEAST )
			continue;

		float inner = stopping_inner ( in, one );

		if ( gone <= inner * inner )
			continue;

		float part = stopping_part ( in, index, farthest );

		if ( part < 1.0f )
			in.room.stops.push ( body_stop { index, part } );

	}

	for ( const body_stop& stop : in.room.stops ) {

		body& one = in.bodies [ stop.body ];
		pose place = one.place;

		place.position = place.position - in.room.motions [ one.motion ].delta_position * ( 1.0f - stop.part );
		bodies_place ( one, place );
		space_measure_box ( in, one );
		space_place_box ( in, stop.body );

	}

}

float physics::stopping_inner ( const space& in, const body& one ) {

	const shape& form = one.collider;

	if ( form.kind == shape_kind::SPHERE || form.kind == shape_kind::CAPSULE )
		return form.radius;

	if ( form.kind == shape_kind::BOX )
		return stock::min ( form.half.x, stock::min ( form.half.y, form.half.z ) );

	const hull* solid = space_hull_of ( in, form );
	float inner = one.reach;

	for ( const hull_face& face : solid->faces )
		inner = stock::min ( inner, face.offset - stock::dot ( face.normal, solid->centroid ) );

	return inner;

}

float physics::stopping_part ( const space& in, int32_t index, float farthest ) {

	const body& one = in.bodies [ index ];
	stock::vector3 back = in.room.motions [ one.motion ].delta_position;
	bounds before = one.box;
	stock::list < int32_t > found;
	float first = 1.0f;

	before.least = before.least - back;
	before.most = before.most - back;
	tree_query ( in.broad, bounds_grow ( bounds_join ( before, one.box ), farthest ), found );

	for ( int32_t j : found ) {

		const body& other = in.bodies [ j ];
		stock::vector3 way = other.motion == BODIES_FIXED ? back : back - in.room.motions [ other.motion ].delta_position;
		float fraction = 1.0f;

		if ( j != index && !other.collider.sensor && touching_allowed ( in, index, j ) && stopping_meets ( in, one, other, way, fraction ) )
			first = stock::min ( first, fraction );

	}

	return first;

}

bool physics::stopping_meets ( const space& in, const body& one, const body& other, stock::vector3 way, float& fraction ) {

	shape core;
	pose start = one.place;
	pose middle;
	ray_hit hit;

	core.kind = shape_kind::SPHERE;
	core.radius = stopping_inner ( in, one ) * STOPPING_CORE;
	middle.position = one.center - way;

	if ( stock::length_squared ( way ) == 0.0f || !stopping_cast ( in, core, middle, way, other, hit ) )
		return false;

	fraction = hit.fraction;

	if ( fraction <= 0.0f )
		return stopping_presses ( in, middle.position, core.radius, way, other );

	start.position = start.position - way;

	if ( stopping_cast ( in, one.collider, start, way, other, hit ) && hit.fraction > 0.0f )
		fraction = stock::min ( fraction, hit.fraction );

	return true;

}

bool physics::stopping_presses ( const space& in, stock::vector3 center, float core, stock::vector3 way, const body& other ) {

	closest_found near;

	if ( const mesh* ground = space_mesh_of ( in, other.collider ) ) {

		if ( !tracing_closest ( *ground, bodies_shape_pose ( other ), center, core * 2.0f, near ) )
			return false;

	} else {

		near = casting_closest ( other.collider, space_hull_of ( in, other.collider ), bodies_shape_pose ( other ), center );

	}

	return !near.inside && stock::dot ( near.normal, way ) < 0.0f;

}

bool physics::stopping_cast ( const space& in, const shape& form, const pose& start, stock::vector3 way, const body& other, ray_hit& out ) {

	const hull* solid = space_hull_of ( in, form );
	pose from = pose_multiply ( start, form.offset );
	pose at = bodies_shape_pose ( other );

	if ( const mesh* ground = space_mesh_of ( in, other.collider ) )
		return tracing_sweep ( form, solid, from, way, *ground, at, out );

	return casting_shape ( form, solid, from, way, other.collider, space_hull_of ( in, other.collider ), at, out );

}