#include "physics/collision/casting/casting.h"
#include "physics/geometry/distance/distance.h"
#include "stock/math/scalar/scalar.h"

bool physics::casting_ray_sphere ( stock::vector3 center, float radius, stock::vector3 from, stock::vector3 way, float& fraction, stock::vector3& normal ) {

	stock::vector3 start = from - center;
	float a = stock::dot ( way, way );
	float b = stock::dot ( start, way );
	float c = stock::dot ( start, start ) - radius * radius;

	if ( c <= 0.0f || !( a > FRAMES_TINY ) )
		return false;

	float spread = b * b - a * c;

	if ( spread < 0.0f )
		return false;

	float t = ( -b - stock::sqrt ( spread ) ) / a;

	if ( t < 0.0f || t > 1.0f )
		return false;

	fraction = t;
	normal = stock::normalize ( start + way * t );

	return true;

}

bool physics::casting_ray_capsule ( float half_height, float radius, stock::vector3 from, stock::vector3 way, float& fraction, stock::vector3& normal ) {

	float along = 0.0f;
	stock::vector3 bottom = { 0.0f, -half_height, 0.0f };
	stock::vector3 top = { 0.0f, half_height, 0.0f };
	stock::vector3 nearest = frames_closest_on_segment ( from, bottom, top, along );

	if ( stock::length_squared ( from - nearest ) <= radius * radius )
		return false;

	bool found = false;
	float a = way.x * way.x + way.z * way.z;

	if ( a > FRAMES_TINY ) {

		float b = from.x * way.x + from.z * way.z;
		float c = from.x * from.x + from.z * from.z - radius * radius;
		float spread = b * b - a * c;

		if ( spread >= 0.0f ) {

			float t = ( -b - stock::sqrt ( spread ) ) / a;
			float height = from.y + way.y * t;

			if ( t >= 0.0f && t <= 1.0f && stock::abs ( height ) <= half_height ) {

				fraction = t;
				normal = stock::normalize ( stock::vector3 { from.x + way.x * t, 0.0f, from.z + way.z * t } );
				found = true;

			}

		}

	}

	for ( int32_t end = 0; end < 2; end++ ) {

		float t = 0.0f;
		stock::vector3 facing;

		if ( casting_ray_sphere ( end == 0 ? bottom : top, radius, from, way, t, facing ) && ( !found || t < fraction ) ) {

			fraction = t;
			normal = facing;
			found = true;

		}

	}

	return found;

}

bool physics::casting_ray_box ( stock::vector3 half, stock::vector3 from, stock::vector3 way, float& fraction, stock::vector3& normal ) {

	const float start [ 3 ] = { from.x, from.y, from.z };
	const float step [ 3 ] = { way.x, way.y, way.z };
	const float size [ 3 ] = { half.x, half.y, half.z };
	float enter = -FRAMES_HUGE;
	float leave = FRAMES_HUGE;
	int32_t axis = -1;
	float side = 0.0f;

	for ( int32_t i = 0; i < 3; i++ ) {

		if ( stock::abs ( step [ i ] ) < FRAMES_TINY ) {

			if ( stock::abs ( start [ i ] ) > size [ i ] )
				return false;

			continue;

		}

		float one = ( -size [ i ] - start [ i ] ) / step [ i ];
		float two = ( size [ i ] - start [ i ] ) / step [ i ];
		float near = stock::min ( one, two );

		if ( near > enter ) {

			enter = near;
			axis = i;
			side = one < two ? -1.0f : 1.0f;

		}

		leave = stock::min ( leave, stock::max ( one, two ) );

		if ( enter > leave )
			return false;

	}

	if ( axis < 0 || enter < 0.0f || enter > 1.0f )
		return false;

	fraction = enter;
	normal = { axis == 0 ? side : 0.0f, axis == 1 ? side : 0.0f, axis == 2 ? side : 0.0f };

	return true;

}

bool physics::casting_ray_hull ( const hull_view& solid, stock::vector3 from, stock::vector3 way, float& fraction, stock::vector3& normal ) {

	float enter = 0.0f;
	float leave = 1.0f;
	int32_t face = -1;

	for ( int32_t f = 0; f < solid.face_count; f++ ) {

		const hull_face& plane = solid.faces [ f ];
		float gap = plane.offset - stock::dot ( plane.normal, from );
		float rate = stock::dot ( plane.normal, way );

		if ( rate == 0.0f ) {

			if ( gap < 0.0f )
				return false;

			continue;

		}

		float t = gap / rate;

		if ( rate < 0.0f ) {

			if ( t > enter ) {

				enter = t;
				face = f;

			}

		} else {

			leave = stock::min ( leave, t );

		}

		if ( enter > leave )
			return false;

	}

	if ( face < 0 )
		return false;

	fraction = enter;
	normal = solid.faces [ face ].normal;

	return true;

}

bool physics::casting_ray ( const shape& one, const hull* solid, const pose& at, stock::vector3 from, stock::vector3 way, ray_hit& out ) {

	stock::vector3 start = pose_point_back ( at, from );
	stock::vector3 step = pose_vector_back ( at, way );
	float fraction = 0.0f;
	stock::vector3 normal;
	bool found = false;

	if ( one.kind == shape_kind::SPHERE ) {

		found = casting_ray_sphere ( { 0.0f, 0.0f, 0.0f }, one.radius, start, step, fraction, normal );

	} else if ( one.kind == shape_kind::CAPSULE ) {

		found = casting_ray_capsule ( one.half_height, one.radius, start, step, fraction, normal );

	} else if ( one.kind == shape_kind::BOX ) {

		found = casting_ray_box ( one.half, start, step, fraction, normal );

	} else if ( solid ) {

		found = casting_ray_hull ( hulls_view ( *solid ), start, step, fraction, normal );

	}

	if ( !found )
		return false;

	out.hit = true;
	out.fraction = fraction;
	out.point = from + way * fraction;
	out.normal = pose_vector ( at, normal );

	return true;

}

float physics::casting_distance ( const shape& a, const hull* hull_a, const pose& at_a, const shape& b, const hull* hull_b, const pose& at_b, stock::vector3& normal, stock::vector3& point_a, stock::vector3& point_b, bool& overlap ) {

	shape_points room_a;
	shape_points room_b;

	return casting_apart ( shapes_proxy ( a, hull_a, room_a ), at_a, shapes_proxy ( b, hull_b, room_b ), at_b, normal, point_a, point_b, overlap );

}

float physics::casting_apart ( const proxy& a, const pose& at_a, const proxy& b, const pose& at_b, stock::vector3& normal, stock::vector3& point_a, stock::vector3& point_b, bool& overlap ) {

	distance_result found = distance_between ( a, b, pose_between ( at_a, at_b ) );

	overlap = found.overlap || found.distance <= 0.0f;
	normal = pose_vector ( at_a, found.normal );
	point_a = pose_point ( at_a, found.point_a );
	point_b = pose_point ( at_a, found.point_b );

	return found.distance;

}

bool physics::casting_shape ( const shape& moving, const hull* moving_hull, const pose& start, stock::vector3 translation, const shape& target, const hull* target_hull, const pose& at, ray_hit& out ) {

	shape_points room_moving;
	shape_points room_target;

	return casting_sweep ( shapes_proxy ( moving, moving_hull, room_moving ), start, translation, shapes_proxy ( target, target_hull, room_target ), at, out );

}

bool physics::casting_sweep ( const proxy& moving, const pose& start, stock::vector3 translation, const proxy& target, const pose& at, ray_hit& out ) {

	float t = 0.0f;
	float travel = stock::length ( translation );

	for ( int32_t round = 0; round < CASTING_ROUNDS; round++ ) {

		pose here = start;
		stock::vector3 normal;
		stock::vector3 on_moving;
		stock::vector3 on_target;
		bool overlap = false;

		here.position = start.position + translation * t;

		float gap = casting_apart ( moving, here, target, at, normal, on_moving, on_target, overlap );

		if ( overlap || gap < CASTING_TOLERANCE ) {

			out.hit = true;
			out.fraction = t;
			out.point = overlap ? here.position : on_target;
			out.normal = overlap || stock::length_squared ( normal ) == 0.0f ? ( travel > 0.0f ? -translation / travel : stock::vector3 { 0.0f, 1.0f, 0.0f } ) : -normal;

			return true;

		}

		float approach = stock::dot ( translation, normal );

		if ( !( approach > FRAMES_TINY ) )
			return false;

		t += ( gap - CASTING_TOLERANCE * 0.5f ) / approach;

		if ( t > 1.0f )
			return false;

	}

	return false;

}

physics::closest_found physics::casting_closest ( const shape& one, const hull* solid, const pose& at, stock::vector3 point ) {

	closest_found made;
	shape_points room;
	proxy body = shapes_proxy ( one, solid, room );
	proxy probe;
	stock::vector3 local = pose_point_back ( at, point );

	probe.points = &local;
	probe.count = 1;

	distance_result found = distance_between ( body, probe, pose ( ) );

	if ( found.overlap || found.distance <= 0.0f ) {

		made.inside = true;
		made.point = point;
		made.distance = 0.0f;

		return made;

	}

	made.point = pose_point ( at, found.point_a );
	made.normal = pose_vector ( at, found.normal );
	made.distance = found.distance;

	return made;

}