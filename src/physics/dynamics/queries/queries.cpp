#include "physics/dynamics/queries/queries.h"
#include "physics/collision/tracing/tracing.h"
#include "physics/dynamics/pieces/pieces.h"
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

void physics::queries_add_moved ( const space& in, const query_filter& filter, stock::list < int32_t >& found ) {

	if ( !filter.moved )
		return;

	for ( const moved_body& one : *filter.moved ) {

		bool known = in.bodies [ one.body ].frame != filter.frame;

		for ( int32_t i = 0; i < found.count ( ) && !known; i++ )
			known = found [ i ] == one.body;

		if ( !known )
			found.push ( one.body );

	}

}

physics::pose physics::queries_pose ( const space& in, int32_t index, const shape& form, const query_filter& filter ) {

	pose body = bodies_pose ( in.bodies [ index ], filter.block );
	pose offset = form.offset;

	for ( int32_t i = 0; filter.moved && i < filter.moved->count ( ); i++ ) {

		const moved_body& one = ( *filter.moved ) [ i ];

		if ( one.body != index )
			continue;

		if ( one.piece == 0 )
			body = pose_shifted ( one.place, one.block - filter.block );
		else if ( one.piece == form.source )
			offset = pose_multiply ( one.place, form.offset );

	}

	return pose_multiply ( body, offset );

}

bool physics::queries_better ( const query_hit& found, float fraction, uint64_t key ) {

	return !found.hit || fraction < found.fraction || ( fraction == found.fraction && key < found.key );

}

void physics::queries_take ( query_hit& found, const body& one, int32_t index, const shape& form, float fraction, stock::vector3 point, stock::vector3 normal ) {

	if ( !queries_better ( found, fraction, one.key ) )
		return;

	found.hit = true;
	found.body = index;
	found.key = one.key;
	found.source = form.source;
	found.fraction = fraction;
	found.point = point;
	found.normal = normal;

}

void physics::queries_ray_body ( const space& in, int32_t index, stock::vector3 from, stock::vector3 way, const query_filter& filter, query_hit& out ) {

	if ( !queries_accepts ( in, index, filter ) )
		return;

	const body& one = in.bodies [ index ];

	for ( int32_t p = 0; p < pieces_count ( in, one ); p++ ) {

		const shape& form = pieces_at ( in, one, p );
		const mesh* ground = space_mesh_of ( in, form );
		pose at = queries_pose ( in, index, form, filter );
		ray_hit hit;

		if ( ground ? tracing_ray ( *ground, at, from, way, hit ) : casting_ray ( form, space_hull_of ( in, form ), at, from, way, hit ) )
			if ( surfaces_meet ( one, form, filter.one_way, hit, way ) )
				queries_take ( out, one, index, form, hit.fraction, hit.point, hit.normal );

	}

}

bool physics::queries_ray ( const space& in, stock::vector3 from, stock::vector3 to, const query_filter& filter, query_hit& out ) {

	const tree& bodies = space_tree ( in, filter.frame );
	stock::vector3 way = to - from;
	stock::vector3 start = from + filter.block;
	float slack = QUERIES_SLACK * ( 1.0f + 1.0f / stock::max ( stock::length ( way ), QUERIES_SLACK ) );
	float reach = 1.0f;
	tree_walk walk;

	out = query_hit ( );
	tree_ray_start ( bodies, walk );

	for ( int32_t index = tree_ray_next ( bodies, start, way, reach, walk ); index != TREE_ABSENT; index = tree_ray_next ( bodies, start, way, reach, walk ) ) {

		queries_ray_body ( in, index, from, way, filter, out );

		if ( out.hit )
			reach = stock::min ( 1.0f, out.fraction + slack );

	}

	for ( int32_t i = 0; filter.moved && i < filter.moved->count ( ); i++ )
		if ( in.bodies [ ( *filter.moved ) [ i ].body ].frame == filter.frame )
			queries_ray_body ( in, ( *filter.moved ) [ i ].body, from, way, filter, out );

	return out.hit;

}
bool physics::queries_cast ( const space& in, const shape& moving, const hull* moving_hull, const pose& start, stock::vector3 translation, const query_filter& filter, query_hit& out ) {

	stock::list < int32_t > found;
	pose end = start;
	pose from = pose_multiply ( start, moving.offset );

	end.position = start.position + translation;
	out = query_hit ( );

	bounds swept = bounds_join ( shapes_bounds ( moving, moving_hull, start ), shapes_bounds ( moving, moving_hull, end ) );

	tree_query ( space_tree ( in, filter.frame ), bounds_shifted ( swept, filter.block ), found );
	queries_add_moved ( in, filter, found );

	for ( int32_t index : found ) {

		if ( !queries_accepts ( in, index, filter ) )
			continue;

		const body& one = in.bodies [ index ];

		for ( int32_t p = 0; p < pieces_count ( in, one ); p++ ) {

			const shape& form = pieces_at ( in, one, p );
			const mesh* ground = space_mesh_of ( in, form );
			pose at = queries_pose ( in, index, form, filter );
			ray_hit hit;

			if ( ground ? tracing_sweep ( moving, moving_hull, from, translation, *ground, at, hit ) : casting_shape ( moving, moving_hull, from, translation, form, space_hull_of ( in, form ), at, hit ) )
				if ( surfaces_meet ( one, form, filter.one_way, hit, translation ) )
					queries_take ( out, one, index, form, hit.fraction, hit.point, hit.normal );

		}

	}

	return out.hit;

}

int32_t physics::queries_overlap ( const space& in, const shape& probe, const hull* probe_hull, const pose& at, const query_filter& filter, stock::list < int32_t >& out ) {

	stock::list < int32_t > found;

	pose placed = pose_multiply ( at, probe.offset );

	out.clear ( );
	tree_query ( space_tree ( in, filter.frame ), bounds_shifted ( shapes_bounds ( probe, probe_hull, at ), filter.block ), found );
	queries_add_moved ( in, filter, found );

	for ( int32_t index : found ) {

		if ( !queries_accepts ( in, index, filter ) )
			continue;

		const body& one = in.bodies [ index ];
		stock::vector3 normal;
		stock::vector3 on_probe;
		stock::vector3 on_body;
		bool overlap = false;

		for ( int32_t p = 0; p < pieces_count ( in, one ) && !overlap; p++ ) {

			const shape& form = pieces_at ( in, one, p );
			pose there = queries_pose ( in, index, form, filter );

			if ( filter.one_way != one_way_rule::SOLID && surfaces_one_way ( form ) )
				continue;

			if ( const mesh* ground = space_mesh_of ( in, form ) )
				overlap = tracing_touches ( probe, probe_hull, placed, *ground, there );
			else
				casting_distance ( probe, probe_hull, placed, form, space_hull_of ( in, form ), there, normal, on_probe, on_body, overlap );

		}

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
	tree_query ( space_tree ( in, filter.frame ), bounds_shifted ( bounds_grow ( bounds_around ( point ), reach ), filter.block ), found );
	queries_add_moved ( in, filter, found );

	for ( int32_t index : found ) {

		if ( !queries_accepts ( in, index, filter ) )
			continue;

		const body& one = in.bodies [ index ];

		for ( int32_t p = 0; p < pieces_count ( in, one ); p++ ) {

			const shape& form = pieces_at ( in, one, p );
			const mesh* ground = space_mesh_of ( in, form );
			pose at = queries_pose ( in, index, form, filter );
			closest_found near;

			if ( !ground )
				near = casting_closest ( form, space_hull_of ( in, form ), at, point );
			else if ( !tracing_closest ( *ground, at, point, reach, near ) )
				continue;

			if ( near.distance <= reach )
				queries_take ( out, one, index, form, near.distance, near.point, near.normal );

		}

	}

	return out.hit;

}

void physics::queries_through_mesh ( const mesh& ground, const pose& at, const query_passage& of, stock::vector3 from, stock::vector3 way, stock::list < query_passage >& out ) {

	stock::list < mesh_crossing > crossings;
	bool inside = false;

	tracing_crossings ( ground, at, from, way, crossings );

	for ( int32_t i = 0; i < crossings.count ( ); i++ ) {

		const mesh_crossing& here = crossings [ i ];
		mesh_face room;
		stock::vector3 normal = pose_vector ( at, meshes_face ( ground, here.face, room ).normal );

		if ( here.front == inside && i > 0 )
			continue;

		if ( !inside ) {

			query_passage& made = out.push ( of );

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

void physics::queries_through_piece ( const space& in, int32_t index, const shape& form, const pose& at, stock::vector3 from, stock::vector3 way, stock::list < query_passage >& out ) {

	const body& one = in.bodies [ index ];
	const hull* solid = space_hull_of ( in, form );
	stock::vector3 to = from + way;
	query_passage made;
	ray_hit enter;
	ray_hit leave;

	made.body = index;
	made.key = one.key;
	made.source = form.source;

	if ( const mesh* ground = space_mesh_of ( in, form ) ) {

		queries_through_mesh ( *ground, at, made, from, way, out );

		return;

	}

	made.enters = casting_ray ( form, solid, at, from, way, enter );

	if ( !made.enters && !casting_closest ( form, solid, at, from ).inside )
		return;

	made.leaves = casting_ray ( form, solid, at, to, -way, leave );
	made.enter = made.enters ? enter.fraction : 0.0f;
	made.enter_point = made.enters ? enter.point : from;
	made.enter_normal = enter.normal;
	made.leave = made.leaves ? stock::max ( 1.0f - leave.fraction, made.enter ) : 1.0f;
	made.leave_point = made.leaves ? leave.point : to;
	made.leave_normal = leave.normal;
	out.push ( made );

}

int32_t physics::queries_through ( const space& in, stock::vector3 from, stock::vector3 to, const query_filter& filter, stock::list < query_passage >& out ) {

	stock::list < int32_t > found;
	stock::vector3 way = to - from;

	out.clear ( );
	tree_ray ( space_tree ( in, filter.frame ), from + filter.block, way, 1.0f, found );
	queries_add_moved ( in, filter, found );

	for ( int32_t index : found ) {

		if ( !queries_accepts ( in, index, filter ) )
			continue;

		const body& one = in.bodies [ index ];

		for ( int32_t p = 0; p < pieces_count ( in, one ); p++ ) {

			const shape& form = pieces_at ( in, one, p );

			queries_through_piece ( in, index, form, queries_pose ( in, index, form, filter ), from, way, out );

		}

	}

	stock::sort_stable ( out, [ ] ( const query_passage& x, const query_passage& y ) {

		return x.enter < y.enter || ( x.enter == y.enter && x.key < y.key );

	} );

	return out.count ( );

}