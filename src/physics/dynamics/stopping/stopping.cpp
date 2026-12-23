#include "physics/dynamics/stopping/stopping.h"
#include "physics/collision/tracing/tracing.h"
#include "physics/dynamics/pieces/pieces.h"
#include "physics/dynamics/surfaces/surfaces.h"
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

		float inner = FRAMES_HUGE;

		for ( int32_t p = 0; p < pieces_count ( in, one ); p++ )
			inner = stock::min ( inner, stopping_inner ( in, pieces_at ( in, one, p ) ) );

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
		bodies_place ( one, place, one.block );
		space_measure_box ( in, one );
		space_place_box ( in, stop.body );

	}

}

float physics::stopping_inner ( const space& in, const shape& form ) {

	if ( form.kind == shape_kind::SPHERE || form.kind == shape_kind::CAPSULE )
		return form.radius;

	if ( form.kind == shape_kind::BOX )
		return stock::min ( form.half.x, stock::min ( form.half.y, form.half.z ) );

	const hull* solid = space_hull_of ( in, form );
	float inner = FRAMES_HUGE;

	if ( !solid )
		return inner;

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
	tree_query ( space_tree ( in, one.frame ), bounds_grow ( bounds_join ( before, one.box ), farthest ), found );

	for ( int32_t j : found ) {

		const body& other = in.bodies [ j ];
		stock::vector3 way = other.motion == BODIES_FIXED ? back : back - in.room.motions [ other.motion ].delta_position;
		float fraction = 1.0f;

		if ( j == index || other.collider.sensor || !touching_allowed ( in, index, j ) )
			continue;

		for ( int32_t p = 0; p < pieces_count ( in, one ); p++ )
			for ( int32_t q = 0; q < pieces_count ( in, other ); q++ )
				if ( stopping_meets ( in, one, pieces_at ( in, one, p ), other, pieces_at ( in, other, q ), way, fraction ) )
					first = stock::min ( first, fraction );

	}

	return first;

}

bool physics::stopping_meets ( const space& in, const body& one, const shape& form, const body& other, const shape& target, stock::vector3 way, float& fraction ) {

	shape core;
	pose start = one.place;
	pose middle;
	pose at = pose_multiply ( bodies_pose ( other, one.block ), target.offset );
	ray_hit hit;

	core.kind = shape_kind::SPHERE;
	core.radius = stopping_inner ( in, form ) * STOPPING_CORE;
	middle.position = pose_point ( one.place, shapes_middle ( form, space_hull_of ( in, form ) ) ) - way;

	if ( stock::length_squared ( way ) == 0.0f || !stopping_cast ( in, core, middle, way, target, at, hit ) )
		return false;

	fraction = hit.fraction;

	bool one_way = surfaces_one_way ( form ) || surfaces_one_way ( target );

	if ( one_way && ( fraction <= 0.0f || !surfaces_block ( other, target, hit.normal, way ) || !surfaces_block ( one, form, -hit.normal, -way ) ) )
		return false;

	if ( fraction <= 0.0f )
		return stopping_presses ( in, middle.position, core.radius, way, target, at );

	start.position = start.position - way;

	if ( stopping_cast ( in, form, start, way, target, at, hit ) && hit.fraction > 0.0f )
		fraction = stock::min ( fraction, hit.fraction );

	return true;

}

bool physics::stopping_presses ( const space& in, stock::vector3 center, float core, stock::vector3 way, const shape& target, const pose& at ) {

	closest_found near;

	if ( const mesh* ground = space_mesh_of ( in, target ) ) {

		if ( !tracing_closest ( *ground, at, center, core * 2.0f, near ) )
			return false;

	} else {

		near = casting_closest ( target, space_hull_of ( in, target ), at, center );

	}

	return !near.inside && stock::dot ( near.normal, way ) < 0.0f;

}

bool physics::stopping_cast ( const space& in, const shape& form, const pose& start, stock::vector3 way, const shape& target, const pose& at, ray_hit& out ) {

	const hull* solid = space_hull_of ( in, form );
	pose from = pose_multiply ( start, form.offset );

	if ( const mesh* ground = space_mesh_of ( in, target ) )
		return tracing_sweep ( form, solid, from, way, *ground, at, out );

	return casting_shape ( form, solid, from, way, target, space_hull_of ( in, target ), at, out );

}