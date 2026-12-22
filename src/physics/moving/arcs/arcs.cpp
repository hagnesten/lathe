#include "physics/moving/arcs/arcs.h"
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

bool physics::arcs_cast_body ( const arc& of, const shape& moving, const hull* moving_hull, stock::quaternion turned, const body& target, const hull* target_hull, arc_hit& out ) {

	pose at = bodies_shape_pose ( target );
	double time = 0.0;

	for ( int32_t round = 1; round <= ARCS_ROUNDS; round++ ) {

		pose body;
		stock::vector3 normal;
		stock::vector3 on_moving;
		stock::vector3 on_target;
		bool overlap = false;

		body.position = stock::rough ( arcs_place ( of, time ) );
		body.rotation = turned;

		double gap = static_cast < double > ( casting_distance ( moving, moving_hull, pose_multiply ( body, moving.offset ), target.collider, target_hull, at, normal, on_moving, on_target, overlap ) );

		if ( overlap )
			return false;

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

bool physics::arcs_cast ( const space& in, const arc& of, const shape& moving, const hull* moving_hull, stock::quaternion turned, const query_filter& filter, arc_hit& out ) {

	stock::list < int32_t > found;
	pose still;

	still.rotation = turned;

	bounds shape_box = shapes_bounds ( moving, moving_hull, still );
	bounds path = arcs_bounds ( of );

	path.least = path.least + shape_box.least;
	path.most = path.most + shape_box.most;
	out = arc_hit ( );
	tree_query ( in.broad, bounds_grow ( path, static_cast < float > ( ARCS_SKIN ) * 2.0f ), found );

	for ( int32_t index : found ) {

		if ( !queries_accepts ( in, index, filter ) )
			continue;

		const body& one = in.bodies [ index ];
		arc_hit made;

		if ( !arcs_cast_body ( of, moving, moving_hull, turned, one, space_hull_of ( in, one.collider ), made ) )
			continue;

		if ( out.hit && ( made.time > out.time || ( made.time == out.time && one.key > out.key ) ) )
			continue;

		out = made;
		out.body = index;
		out.key = one.key;

	}

	return out.hit;

}