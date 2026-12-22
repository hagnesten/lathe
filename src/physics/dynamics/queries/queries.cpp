#include "physics/dynamics/queries/queries.h"
#include "physics/collision/tracing/tracing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"

bool physics::queries_accepts ( const space& in, int32_t index, const query_filter& filter ) {

	const body* one = space_body ( in, index );

	if ( !one || !one->has_shape || index == filter.skip || index == filter.skip_too )
		return false;

	if ( one->collider.sensor && !filter.sensors )
		return false;

	return ( ( filter.layers >> ( one->collider.layer % SHAPES_LAYERS ) ) & 1u ) != 0;

}

bool physics::queries_better ( const query_hit& found, float fraction, uint64_t key ) {

	return !found.hit || fraction < found.fraction || ( fraction == found.fraction && key < found.key );

}

bool physics::queries_ray ( const space& in, stock::vector3 from, stock::vector3 to, const query_filter& filter, query_hit& out ) {

	stock::list < int32_t > found;
	stock::vector3 way = to - from;

	out = query_hit ( );
	tree_ray ( in.broad, from, way, 1.0f, found );

	for ( int32_t index : found ) {

		if ( !queries_accepts ( in, index, filter ) )
			continue;

		const body& one = in.bodies [ index ];
		const mesh* ground = space_mesh_of ( in, one.collider );
		ray_hit hit;
		bool met = ground ? tracing_ray ( *ground, bodies_shape_pose ( one ), from, way, hit ) : casting_ray ( one.collider, space_hull_of ( in, one.collider ), bodies_shape_pose ( one ), from, way, hit );

		if ( !met || !queries_better ( out, hit.fraction, one.key ) )
			continue;

		out.hit = true;
		out.body = index;
		out.key = one.key;
		out.fraction = hit.fraction;
		out.point = hit.point;
		out.normal = hit.normal;

	}

	return out.hit;

}

bool physics::queries_cast ( const space& in, const shape& moving, const hull* moving_hull, const pose& start, stock::vector3 translation, const query_filter& filter, query_hit& out ) {

	stock::list < int32_t > found;
	pose end = start;

	end.position = start.position + translation;
	out = query_hit ( );

	bounds swept = bounds_join ( shapes_bounds ( moving, moving_hull, start ), shapes_bounds ( moving, moving_hull, end ) );

	tree_query ( in.broad, swept, found );

	for ( int32_t index : found ) {

		if ( !queries_accepts ( in, index, filter ) )
			continue;

		const body& one = in.bodies [ index ];
		const mesh* ground = space_mesh_of ( in, one.collider );
		pose from = pose_multiply ( start, moving.offset );
		ray_hit hit;
		bool met = ground ? tracing_sweep ( moving, moving_hull, from, translation, *ground, bodies_shape_pose ( one ), hit ) : casting_shape ( moving, moving_hull, from, translation, one.collider, space_hull_of ( in, one.collider ), bodies_shape_pose ( one ), hit );

		if ( !met || !queries_better ( out, hit.fraction, one.key ) )
			continue;

		out.hit = true;
		out.body = index;
		out.key = one.key;
		out.fraction = hit.fraction;
		out.point = hit.point;
		out.normal = hit.normal;

	}

	return out.hit;

}

int32_t physics::queries_overlap ( const space& in, const shape& probe, const hull* probe_hull, const pose& at, const query_filter& filter, stock::list < int32_t >& out ) {

	stock::list < int32_t > found;

	out.clear ( );
	tree_query ( in.broad, shapes_bounds ( probe, probe_hull, at ), found );

	for ( int32_t index : found ) {

		if ( !queries_accepts ( in, index, filter ) )
			continue;

		const body& one = in.bodies [ index ];
		stock::vector3 normal;
		stock::vector3 on_probe;
		stock::vector3 on_body;
		bool overlap = false;

		if ( const mesh* ground = space_mesh_of ( in, one.collider ) )
			overlap = tracing_touches ( probe, probe_hull, pose_multiply ( at, probe.offset ), *ground, bodies_shape_pose ( one ) );
		else
			casting_distance ( probe, probe_hull, pose_multiply ( at, probe.offset ), one.collider, space_hull_of ( in, one.collider ), bodies_shape_pose ( one ), normal, on_probe, on_body, overlap );

		if ( overlap )
			out.push ( index );

	}

	stock::sort_stable ( out, [ & ] ( int32_t x, int32_t y ) {

		return in.bodies [ x ].key < in.bodies [ y ].key;

	} );

	return out.count ( );

}

bool physics::queries_closest ( const space& in, stock::vector3 point, float reach, const query_filter& filter, query_hit& out ) {

	stock::list < int32_t > found;

	out = query_hit ( );
	tree_query ( in.broad, bounds_grow ( bounds_around ( point ), reach ), found );

	for ( int32_t index : found ) {

		if ( !queries_accepts ( in, index, filter ) )
			continue;

		const body& one = in.bodies [ index ];
		const mesh* ground = space_mesh_of ( in, one.collider );
		closest_found near;

		if ( !ground )
			near = casting_closest ( one.collider, space_hull_of ( in, one.collider ), bodies_shape_pose ( one ), point );
		else if ( !tracing_closest ( *ground, bodies_shape_pose ( one ), point, reach, near ) )
			continue;

		if ( near.distance > reach || !queries_better ( out, near.distance, one.key ) )
			continue;

		out.hit = true;
		out.body = index;
		out.key = one.key;
		out.fraction = near.distance;
		out.point = near.point;
		out.normal = near.normal;

	}

	return out.hit;

}

void physics::queries_through_mesh ( const mesh& ground, const body& one, int32_t index, stock::vector3 from, stock::vector3 way, stock::list < query_passage >& out ) {

	stock::list < mesh_crossing > crossings;
	pose at = bodies_shape_pose ( one );
	bool inside = false;

	tracing_crossings ( ground, at, from, way, crossings );

	for ( int32_t i = 0; i < crossings.count ( ); i++ ) {

		const mesh_crossing& here = crossings [ i ];
		stock::vector3 normal = pose_vector ( at, ground.faces [ here.face ].normal );

		if ( here.front == inside && i > 0 )
			continue;

		if ( !inside ) {

			query_passage& made = out.emplace ( );

			made.body = index;
			made.key = one.key;
			made.enters = here.front;
			made.enter = here.front ? here.fraction : 0.0f;
			made.enter_point = from + way * made.enter;
			made.enter_normal = here.front ? normal : stock::vector3 ( );
			made.leave = 1.0f;
			made.leave_point = from + way;

		}

		inside = here.front;

		if ( inside )
			continue;

		query_passage& last = out.back ( );

		last.leaves = true;
		last.leave = here.fraction;
		last.leave_point = from + way * here.fraction;
		last.leave_normal = normal;

	}

}

int32_t physics::queries_through ( const space& in, stock::vector3 from, stock::vector3 to, const query_filter& filter, stock::list < query_passage >& out ) {

	stock::list < int32_t > found;
	stock::vector3 way = to - from;

	out.clear ( );
	tree_ray ( in.broad, from, way, 1.0f, found );

	for ( int32_t index : found ) {

		if ( !queries_accepts ( in, index, filter ) )
			continue;

		const body& one = in.bodies [ index ];

		if ( const mesh* ground = space_mesh_of ( in, one.collider ) ) {

			queries_through_mesh ( *ground, one, index, from, way, out );

			continue;

		}

		const hull* solid = space_hull_of ( in, one.collider );
		pose at = bodies_shape_pose ( one );
		ray_hit enter;
		ray_hit leave;
		bool enters = casting_ray ( one.collider, solid, at, from, way, enter );

		if ( !enters && !casting_closest ( one.collider, solid, at, from ).inside )
			continue;

		bool leaves = casting_ray ( one.collider, solid, at, to, -way, leave );
		query_passage& made = out.emplace ( );

		made.body = index;
		made.key = one.key;
		made.enters = enters;
		made.enter = enters ? enter.fraction : 0.0f;
		made.enter_point = enters ? enter.point : from;
		made.enter_normal = enter.normal;
		made.leaves = leaves;
		made.leave = leaves ? stock::max ( 1.0f - leave.fraction, made.enter ) : 1.0f;
		made.leave_point = leaves ? leave.point : to;
		made.leave_normal = leave.normal;

	}

	stock::sort_stable ( out, [ ] ( const query_passage& x, const query_passage& y ) {

		return x.enter < y.enter || ( x.enter == y.enter && x.key < y.key );

	} );

	return out.count ( );

}