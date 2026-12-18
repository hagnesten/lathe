#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/matrices/matrices.h"

#define FRAMES_TINY 1.0e-12f
#define FRAMES_HUGE 3.0e38f

namespace physics {

	struct pose {

		stock::vector3 position;
		stock::quaternion rotation;

	};

	struct bounds {

		stock::vector3 least = { FRAMES_HUGE, FRAMES_HUGE, FRAMES_HUGE };
		stock::vector3 most = { -FRAMES_HUGE, -FRAMES_HUGE, -FRAMES_HUGE };

	};

	struct softness {

		float bias_rate = 0.0f;
		float mass_scale = 1.0f;
		float impulse_scale = 0.0f;

	};

	pose pose_multiply ( const pose& a, const pose& b );

	pose pose_inverse ( const pose& a );

	pose pose_between ( const pose& from, const pose& to );

	stock::vector3 pose_point ( const pose& a, stock::vector3 point );

	stock::vector3 pose_point_back ( const pose& a, stock::vector3 point );

	stock::vector3 pose_vector ( const pose& a, stock::vector3 direction );

	stock::vector3 pose_vector_back ( const pose& a, stock::vector3 direction );

	bounds bounds_around ( stock::vector3 point );

	bounds bounds_add ( const bounds& a, stock::vector3 point );

	bounds bounds_join ( const bounds& a, const bounds& b );

	bounds bounds_grow ( const bounds& a, float margin );

	bool bounds_overlap ( const bounds& a, const bounds& b );

	bool bounds_contains ( const bounds& outer, const bounds& inner );

	float bounds_perimeter ( const bounds& a );

	bool bounds_ray ( const bounds& a, stock::vector3 from, stock::vector3 way, float reach );

	void frames_tangents ( stock::vector3 normal, stock::vector3& first, stock::vector3& second );

	stock::quaternion frames_integrate ( stock::quaternion turn, stock::vector3 spin, float step );

	stock::matrix3 frames_rotate_inertia ( const stock::matrix3& local, stock::quaternion rotation );

	softness frames_soft ( float hertz, float damping, float step );

	float frames_wrap_angle ( float angle );

	stock::vector3 frames_closest_on_segment ( stock::vector3 point, stock::vector3 from, stock::vector3 to, float& along );

	void frames_closest_segments ( stock::vector3 p1, stock::vector3 q1, stock::vector3 p2, stock::vector3 q2, float& s, float& t, stock::vector3& c1, stock::vector3& c2 );

}