#include "physics/collision/tracing/tracing.h"
#include "stock/containers/sorting/sorting.h"

bool physics::tracing_ray ( const mesh& ground, const pose& at, stock::vector3 from, stock::vector3 way, ray_hit& out ) {

	stock::list < mesh_crossing > crossings;

	tracing_crossings ( ground, at, from, way, crossings );

	for ( const mesh_crossing& one : crossings ) {

		if ( !one.front )
			continue;

		mesh_face room;

		out.hit = true;
		out.fraction = one.fraction;
		out.point = from + way * one.fraction;
		out.normal = pose_vector ( at, meshes_face ( ground, one.face, room ).normal );

		return true;

	}

	return false;

}

void physics::tracing_crossings ( const mesh& ground, const pose& at, stock::vector3 from, stock::vector3 way, stock::list < mesh_crossing >& out ) {

	stock::list < int32_t > parts;
	stock::vector3 start = pose_point_back ( at, from );
	stock::vector3 step = pose_vector_back ( at, way );

	meshes_find_along ( ground, start, step, parts );

	for ( int32_t part : parts ) {

		mesh_crossing made;

		made.face = part;

		if ( meshes_ray ( ground, part, start, step, made.fraction, made.front ) )
			out.push ( made );

	}

	stock::sort_stable ( out, [ ] ( const mesh_crossing& x, const mesh_crossing& y ) {

		return x.fraction < y.fraction;

	} );

}

bool physics::tracing_sweep ( const shape& moving, const hull* form, const pose& start, stock::vector3 translation, const mesh& ground, const pose& at, ray_hit& out ) {

	stock::list < int32_t > parts;
	pose here = pose_between ( at, start );
	pose there = here;
	stock::vector3 way = pose_vector_back ( at, translation );
	shape bare = moving;
	shape_points room;

	bare.offset = pose ( );
	there.position = here.position + way;
	out = ray_hit ( );
	meshes_find ( ground, bounds_grow ( bounds_join ( shapes_bounds ( bare, form, here ), shapes_bounds ( bare, form, there ) ), CASTING_TOLERANCE ), parts );

	proxy body = shapes_proxy ( bare, form, room );
	bool whole = false;

	for ( int32_t part : parts ) {

		mesh_face made;
		const mesh_face& face = meshes_face ( ground, part, made );
		stock::vector3 corners [ 3 ];
		proxy flat;
		ray_hit hit;

		if ( stock::dot ( face.normal, here.position ) < face.offset )
			continue;

		meshes_corners ( ground, part, corners );
		flat.points = corners;
		flat.count = 3;

		if ( !casting_sweep ( body, here, way, flat, pose ( ), hit ) )
			continue;

		mesh_lean lean = meshes_lean ( face, hit.normal );
		bool owns = lean == mesh_lean::KEEP;

		if ( out.hit && ( whole && !owns ? hit.fraction >= out.fraction - TRACING_TIE : !whole && owns ? hit.fraction > out.fraction + TRACING_TIE : hit.fraction >= out.fraction ) )
			continue;

		out = hit;
		whole = owns;

		if ( lean == mesh_lean::FACE )
			out.normal = face.normal;

	}

	if ( !out.hit )
		return false;

	out.point = pose_point ( at, out.point );
	out.normal = pose_vector ( at, out.normal );

	return true;

}

float physics::tracing_gap ( const shape& solid, const hull* form, const pose& place, const mesh& ground, const pose& at, float reach, stock::vector3& normal, bool& overlap ) {

	stock::list < int32_t > parts;
	pose here = pose_between ( at, place );
	shape bare = solid;
	shape_points room;
	float least = FRAMES_HUGE;

	bare.offset = pose ( );
	overlap = false;
	meshes_find ( ground, bounds_grow ( shapes_bounds ( bare, form, here ), reach ), parts );

	proxy body = shapes_proxy ( bare, form, room );

	for ( int32_t part : parts ) {

		stock::vector3 corners [ 3 ];
		stock::vector3 toward;
		stock::vector3 on_body;
		stock::vector3 on_ground;
		proxy flat;

		meshes_corners ( ground, part, corners );
		flat.points = corners;
		flat.count = 3;

		float gap = casting_apart ( body, here, flat, pose ( ), toward, on_body, on_ground, overlap );

		if ( overlap )
			return 0.0f;

		if ( gap < least ) {

			least = gap;
			normal = pose_vector ( at, toward );

		}

	}

	return least;

}

bool physics::tracing_touches ( const shape& solid, const hull* form, const pose& place, const mesh& ground, const pose& at ) {

	stock::vector3 normal;
	bool overlap = false;

	tracing_gap ( solid, form, place, ground, at, 0.0f, normal, overlap );

	return overlap;

}

bool physics::tracing_closest ( const mesh& ground, const pose& at, stock::vector3 point, float reach, closest_found& out ) {

	stock::list < int32_t > parts;
	stock::vector3 here = pose_point_back ( at, point );
	proxy probe;
	bool found = false;

	probe.points = &here;
	probe.count = 1;
	meshes_find ( ground, bounds_grow ( bounds_around ( here ), reach ), parts );

	for ( int32_t part : parts ) {

		stock::vector3 corners [ 3 ];
		mesh_face room;
		proxy flat;

		meshes_corners ( ground, part, corners );
		flat.points = corners;
		flat.count = 3;

		distance_result near = distance_between ( flat, probe, pose ( ) );

		if ( near.distance > reach || ( found && near.distance >= out.distance ) )
			continue;

		found = true;
		out.distance = near.distance;
		out.point = pose_point ( at, near.point_a );
		out.normal = pose_vector ( at, near.distance > 0.0f ? near.normal : meshes_face ( ground, part, room ).normal );

	}

	return found;

}