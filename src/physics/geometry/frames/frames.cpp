#include "physics/geometry/frames/frames.h"
#include "stock/math/scalar/scalar.h"

physics::pose physics::pose_multiply ( const pose& a, const pose& b ) {

	pose made;

	made.rotation = a.rotation * b.rotation;
	made.position = a.position + stock::rotate ( a.rotation, b.position );

	return made;

}

physics::pose physics::pose_inverse ( const pose& a ) {

	pose made;

	made.rotation = stock::conjugate ( a.rotation );
	made.position = -stock::rotate ( made.rotation, a.position );

	return made;

}

physics::pose physics::far_near ( const far_pose& of, stock::vector3 block ) {

	return pose_shifted ( of.at, of.block - block );

}

physics::pose physics::pose_shifted ( const pose& a, stock::vector3 by ) {

	return { a.position + by, a.rotation };

}

physics::pose physics::pose_between ( const pose& from, const pose& to ) {

	return pose_multiply ( pose_inverse ( from ), to );

}

stock::vector3 physics::pose_point ( const pose& a, stock::vector3 point ) {

	return a.position + stock::rotate ( a.rotation, point );

}

stock::vector3 physics::pose_point_back ( const pose& a, stock::vector3 point ) {

	return stock::rotate ( stock::conjugate ( a.rotation ), point - a.position );

}

stock::vector3 physics::pose_vector ( const pose& a, stock::vector3 direction ) {

	return stock::rotate ( a.rotation, direction );

}

stock::vector3 physics::pose_vector_back ( const pose& a, stock::vector3 direction ) {

	return stock::rotate ( stock::conjugate ( a.rotation ), direction );

}

physics::bounds physics::bounds_around ( stock::vector3 point ) {

	bounds made;

	made.least = point;
	made.most = point;

	return made;

}

physics::bounds physics::bounds_add ( const bounds& a, stock::vector3 point ) {

	bounds made;

	made.least = stock::min ( a.least, point );
	made.most = stock::max ( a.most, point );

	return made;

}

physics::bounds physics::bounds_join ( const bounds& a, const bounds& b ) {

	bounds made;

	made.least = stock::min ( a.least, b.least );
	made.most = stock::max ( a.most, b.most );

	return made;

}

physics::bounds physics::bounds_grow ( const bounds& a, float margin ) {

	bounds made;
	stock::vector3 grow = { margin, margin, margin };

	made.least = a.least - grow;
	made.most = a.most + grow;

	return made;

}

physics::bounds physics::bounds_shifted ( const bounds& a, stock::vector3 by ) {

	bounds made = { a.least + by, a.most + by };

	return bounds_grow ( made, stock::max ( stock::abs ( by.x ), stock::max ( stock::abs ( by.y ), stock::abs ( by.z ) ) ) * FRAMES_ROUNDED );

}

bool physics::bounds_overlap ( const bounds& a, const bounds& b ) {

	return a.least.x <= b.most.x && b.least.x <= a.most.x && a.least.y <= b.most.y && b.least.y <= a.most.y && a.least.z <= b.most.z && b.least.z <= a.most.z;

}

bool physics::bounds_contains ( const bounds& outer, const bounds& inner ) {

	return outer.least.x <= inner.least.x && outer.least.y <= inner.least.y && outer.least.z <= inner.least.z && inner.most.x <= outer.most.x && inner.most.y <= outer.most.y && inner.most.z <= outer.most.z;

}

float physics::bounds_perimeter ( const bounds& a ) {

	stock::vector3 size = a.most - a.least;

	return 2.0f * ( size.x * size.y + size.y * size.z + size.z * size.x );

}

bool physics::bounds_ray ( const bounds& a, stock::vector3 from, stock::vector3 way, float reach ) {

	float start [ 3 ] = { from.x, from.y, from.z };
	float step [ 3 ] = { way.x, way.y, way.z };
	float low [ 3 ] = { a.least.x, a.least.y, a.least.z };
	float high [ 3 ] = { a.most.x, a.most.y, a.most.z };
	float enter = 0.0f;
	float leave = reach;

	for ( int32_t i = 0; i < 3; i++ ) {

		if ( stock::abs ( step [ i ] ) < FRAMES_TINY ) {

			if ( start [ i ] < low [ i ] || start [ i ] > high [ i ] )
				return false;

			continue;

		}

		float inverse = 1.0f / step [ i ];
		float one = ( low [ i ] - start [ i ] ) * inverse;
		float two = ( high [ i ] - start [ i ] ) * inverse;

		enter = stock::max ( enter, stock::min ( one, two ) );
		leave = stock::min ( leave, stock::max ( one, two ) );

		if ( enter > leave )
			return false;

	}

	return true;

}

stock::vector3 physics::frames_block ( stock::vector3d at ) {

	double x = stock::floor ( at.x / FRAMES_BLOCK + 0.5 ) * FRAMES_BLOCK;
	double y = stock::floor ( at.y / FRAMES_BLOCK + 0.5 ) * FRAMES_BLOCK;
	double z = stock::floor ( at.z / FRAMES_BLOCK + 0.5 ) * FRAMES_BLOCK;

	return { static_cast < float > ( x ), static_cast < float > ( y ), static_cast < float > ( z ) };

}

stock::vector3 physics::frames_split ( stock::vector3d at, stock::vector3& block ) {

	block = frames_block ( at );

	return stock::relative ( at, stock::precise ( block ) );

}

stock::vector3d physics::frames_whole ( stock::vector3 at, stock::vector3 block ) {

	return stock::precise ( block ) + stock::precise ( at );

}

void physics::frames_tangents ( stock::vector3 normal, stock::vector3& first, stock::vector3& second ) {

	float side = normal.z >= 0.0f ? 1.0f : -1.0f;
	float a = -1.0f / ( side + normal.z );
	float b = normal.x * normal.y * a;

	first = { 1.0f + side * normal.x * normal.x * a, side * b, -side * normal.x };
	second = { b, side + normal.y * normal.y * a, -normal.y };

}

stock::quaternion physics::frames_integrate ( stock::quaternion turn, stock::vector3 spin, float step ) {

	stock::quaternion rate = { spin.x, spin.y, spin.z, 0.0f };
	stock::quaternion change = rate * turn;
	float half = 0.5f * step;
	stock::quaternion moved = { turn.x + change.x * half, turn.y + change.y * half, turn.z + change.z * half, turn.w + change.w * half };

	return stock::normalize ( moved );

}

stock::matrix3 physics::frames_rotate_inertia ( const stock::matrix3& local, stock::quaternion rotation ) {

	stock::matrix3 turn = stock::rotation_matrix ( rotation );

	return turn * local * stock::transpose ( turn );

}

physics::softness physics::frames_soft ( float hertz, float damping, float step ) {

	softness made;

	if ( hertz <= 0.0f )
		return made;

	float omega = 2.0f * stock::pi_float * hertz;
	float a1 = 2.0f * damping + step * omega;
	float a2 = step * omega * a1;
	float a3 = 1.0f / ( 1.0f + a2 );

	made.bias_rate = omega / a1;
	made.mass_scale = a2 * a3;
	made.impulse_scale = a3;

	return made;

}

stock::vector3 physics::frames_closest_on_segment ( stock::vector3 point, stock::vector3 from, stock::vector3 to, float& along ) {

	stock::vector3 span = to - from;
	float size = stock::dot ( span, span );

	along = size > FRAMES_TINY ? stock::clamp ( stock::dot ( point - from, span ) / size, 0.0f, 1.0f ) : 0.0f;

	return from + span * along;

}

void physics::frames_closest_segments ( stock::vector3 p1, stock::vector3 q1, stock::vector3 p2, stock::vector3 q2, float& s, float& t, stock::vector3& c1, stock::vector3& c2 ) {

	stock::vector3 d1 = q1 - p1;
	stock::vector3 d2 = q2 - p2;
	stock::vector3 r = p1 - p2;
	float a = stock::dot ( d1, d1 );
	float e = stock::dot ( d2, d2 );
	float f = stock::dot ( d2, r );

	s = 0.0f;
	t = 0.0f;

	if ( a <= FRAMES_TINY && e <= FRAMES_TINY ) {

		s = 0.0f;
		t = 0.0f;

	} else if ( a <= FRAMES_TINY ) {

		t = stock::clamp ( f / e, 0.0f, 1.0f );

	} else {

		float c = stock::dot ( d1, r );

		if ( e <= FRAMES_TINY ) {

			s = stock::clamp ( -c / a, 0.0f, 1.0f );

		} else {

			float b = stock::dot ( d1, d2 );
			float denominator = a * e - b * b;

			s = denominator > 1.0e-7f * a * e ? stock::clamp ( ( b * f - c * e ) / denominator, 0.0f, 1.0f ) : 0.0f;
			t = ( b * s + f ) / e;

			if ( t < 0.0f ) {

				t = 0.0f;
				s = stock::clamp ( -c / a, 0.0f, 1.0f );

			} else if ( t > 1.0f ) {

				t = 1.0f;
				s = stock::clamp ( ( b - c ) / a, 0.0f, 1.0f );

			}

		}

	}

	c1 = p1 + d1 * s;
	c2 = p2 + d2 * t;

}