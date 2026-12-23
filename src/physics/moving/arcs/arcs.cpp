#include "physics/moving/arcs/arcs.h"
#include "physics/dynamics/pieces/pieces.h"
#include "stock/math/scalar/scalar.h"

stock::vector3d physics::arcs_place ( const arc& of, double time ) {

	return of.from + of.velocity * time + of.pull * ( 0.5 * time * time );

}

stock::vector3d physics::arcs_velocity ( const arc& of, double time ) {

	return of.velocity + of.pull * time;

}

physics::bounds physics::arcs_bounds ( const arc& of ) {

	bounds box = bounds_join ( bounds_around ( stock::rough ( of.from ) ), bounds_around ( stock::rough ( arcs_place ( of, of.time ) ) ) );
	const double speeds [ 3 ] = { of.velocity.x, of.velocity.y, of.velocity.z };
	const double pulls [ 3 ] = { of.pull.x, of.pull.y, of.pull.z };

	for ( int32_t axis = 0; axis < 3; axis++ ) {

		double turn = pulls [ axis ] != 0.0 ? -speeds [ axis ] / pulls [ axis ] : 0.0;

		if ( turn > 0.0 && turn < of.time )
			box = bounds_join ( box, bounds_around ( stock::rough ( arcs_place ( of, turn ) ) ) );

	}

	return box;

}

bool physics::arcs_reach ( double gap, double speed, double pull, double& time ) {

	double inside = speed * speed + 2.0 * pull * gap;

	if ( inside < 0.0 )
		return false;

	double root = stock::sqrt ( inside );
	double below = speed + root;

	if ( !( below > 0.0 ) )
		return false;

	time = 2.0 * gap / below;

	return true;

}

bool physics::arcs_cast_body ( const arc& of, const proxy& moving, const pose& held, const proxy& target, const pose& at, const mesh_face* face, arc_hit& out ) {

	pose turned;
	double time = 0.0;

	turned.rotation = held.rotation;

	for ( int32_t round = 1; round <= ARCS_ROUNDS; round++ ) {

		pose body = turned;
		stock::vector3 normal;
		stock::vector3 on_moving;
		stock::vector3 on_target;
		bool overlap = false;

		body.position = stock::rough ( arcs_place ( of, time ) ) + held.position;

		double gap = static_cast < double > ( casting_apart ( moving, body, target, at, normal, on_moving, on_target, overlap ) );

		if ( overlap )
			return false;

		if ( face && meshes_lean ( *face, pose_vector_back ( at, -normal ) ) == mesh_lean::FACE ) {

			stock::vector3 down = pose_vector_back ( body, pose_vector ( at, -face->normal ) );
			stock::vector3 lowest = pose_point ( body, moving.points [ distance_support ( moving, down ) ] );

			double above = static_cast < double > ( stock::dot ( face->normal, pose_point_back ( at, lowest ) ) - face->offset - moving.radius );
			bool beside = above - ARCS_SKIN < ARCS_NEAR && gap - above > ARCS_SKIN;

			if ( beside && gap - ARCS_SKIN < ARCS_NEAR )
				return false;

			if ( !beside ) {

				normal = pose_vector ( at, -face->normal );
				gap = above;

			}

		}

		stock::vector3d speed = arcs_velocity ( of, time );
		double along = speed.x * static_cast < double > ( normal.x ) + speed.y * static_cast < double > ( normal.y ) + speed.z * static_cast < double > ( normal.z );
		double pull = of.pull.x * static_cast < double > ( normal.x ) + of.pull.y * static_cast < double > ( normal.y ) + of.pull.z * static_cast < double > ( normal.z );
		double left = gap - ARCS_SKIN;

		if ( along > ARCS_ALONG && left < ( round < ARCS_ROUNDS ? ARCS_NEAR : ARCS_SKIN ) ) {

			out.hit = true;
			out.time = time;
			out.point = on_target;
			out.normal = -normal;

			return true;

		}

		double step = 0.0;

		if ( left < ARCS_NEAR ) {

			if ( !( pull > ARCS_ALONG ) )
				return false;

			step = ( ARCS_ALONG * 2.0 - along ) / pull;

		} else if ( !arcs_reach ( left, along, pull, step ) ) {

			return false;

		}

		time += step;

		if ( time > of.time )
			return false;

	}

	return false;

}

bool physics::arcs_cast_mesh ( const arc& of, const proxy& moving, const pose& held, const bounds& path, const mesh& target, const pose& at, arc_hit& out ) {

	stock::list < int32_t > parts;
	shape box;
	pose middle;
	stock::vector3 start = pose_point_back ( at, stock::rough ( of.from ) + held.position );

	box.half = ( path.most - path.least ) * 0.5f;
	middle.position = ( path.least + path.most ) * 0.5f;
	meshes_find ( target, shapes_bounds ( box, nullptr, pose_between ( at, middle ) ), parts );

	for ( int32_t part : parts ) {

		mesh_face room;
		const mesh_face& face = meshes_face ( target, part, room );
		stock::vector3 corners [ 3 ];
		proxy flat;
		arc_hit made;

		if ( stock::dot ( face.normal, start ) < face.offset )
			continue;

		meshes_corners ( target, part, corners );
		flat.points = corners;
		flat.count = 3;

		if ( arcs_cast_body ( of, moving, held, flat, at, &face, made ) && ( !out.hit || made.time < out.time ) )
			out = made;

	}

	return out.hit;

}

bool physics::arcs_cast ( const space& in, const arc& of, const shape& moving, const hull* moving_hull, stock::quaternion turned, const query_filter& filter, arc_hit& out ) {

	stock::list < int32_t > found;
	shape_points room;
	pose still;

	still.rotation = turned;

	proxy body_proxy = shapes_proxy ( moving, moving_hull, room );
	pose held = pose_multiply ( still, moving.offset );

	bounds shape_box = shapes_bounds ( moving, moving_hull, still );
	bounds path = arcs_bounds ( of );

	path.least = path.least + shape_box.least;
	path.most = path.most + shape_box.most;
	out = arc_hit ( );
	path = bounds_grow ( path, static_cast < float > ( ARCS_SKIN ) * 2.0f );
	tree_query ( space_tree ( in, filter.frame ), bounds_shifted ( path, filter.block ), found );

	for ( int32_t index : found ) {

		if ( !queries_accepts ( in, index, filter ) )
			continue;

		const body& one = in.bodies [ index ];

		for ( int32_t p = 0; p < pieces_count ( in, one ); p++ ) {

			const shape& form = pieces_at ( in, one, p );
			const mesh* ground = space_mesh_of ( in, form );
			pose at = pose_multiply ( bodies_pose ( one, filter.block ), form.offset );
			shape_points room_target;
			arc_hit made;
			bool met = ground ? arcs_cast_mesh ( of, body_proxy, held, path, *ground, at, made ) : arcs_cast_body ( of, body_proxy, held, shapes_proxy ( form, space_hull_of ( in, form ), room_target ), at, nullptr, made );

			if ( met && surfaces_one_way ( form ) )
				met = filter.one_way == one_way_rule::SOLID || ( filter.one_way == one_way_rule::OBEY && surfaces_block ( one, form, made.normal, stock::rough ( arcs_velocity ( of, made.time ) ) ) );

			if ( !met || ( out.hit && ( made.time > out.time || ( made.time == out.time && one.key >= out.key ) ) ) )
				continue;

			out = made;
			out.body = index;
			out.key = one.key;

		}

	}

	return out.hit;

}