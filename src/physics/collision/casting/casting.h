#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"
#include "physics/geometry/frames/frames.h"
#include "physics/geometry/shapes/shapes.h"

#define CASTING_ROUNDS 40
#define CASTING_TOLERANCE 0.001f

namespace physics {

	struct ray_hit {

		bool hit = false;
		float fraction = 0.0f;
		stock::vector3 point;
		stock::vector3 normal;

	};

	struct closest_found {

		stock::vector3 point;
		stock::vector3 normal;
		float distance = 0.0f;
		bool inside = false;

	};

	bool casting_ray ( const shape& one, const hull* solid, const pose& at, stock::vector3 from, stock::vector3 way, ray_hit& out );

	bool casting_ray_sphere ( stock::vector3 center, float radius, stock::vector3 from, stock::vector3 way, float& fraction, stock::vector3& normal );

	bool casting_ray_capsule ( float half_height, float radius, stock::vector3 from, stock::vector3 way, float& fraction, stock::vector3& normal );

	bool casting_ray_box ( stock::vector3 half, stock::vector3 from, stock::vector3 way, float& fraction, stock::vector3& normal );

	bool casting_ray_hull ( const hull_view& solid, stock::vector3 from, stock::vector3 way, float& fraction, stock::vector3& normal );

	bool casting_shape ( const shape& moving, const hull* moving_hull, const pose& start, stock::vector3 translation, const shape& target, const hull* target_hull, const pose& at, ray_hit& out );

	float casting_distance ( const shape& a, const hull* hull_a, const pose& at_a, const shape& b, const hull* hull_b, const pose& at_b, stock::vector3& normal, stock::vector3& point_a, stock::vector3& point_b, bool& overlap );

	float casting_apart ( const proxy& a, const pose& at_a, const proxy& b, const pose& at_b, stock::vector3& normal, stock::vector3& point_a, stock::vector3& point_b, bool& overlap );

	bool casting_sweep ( const proxy& moving, const pose& start, stock::vector3 translation, const proxy& target, const pose& at, ray_hit& out );

	closest_found casting_closest ( const shape& one, const hull* solid, const pose& at, stock::vector3 point );

}