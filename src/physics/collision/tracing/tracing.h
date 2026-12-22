#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "physics/geometry/frames/frames.h"
#include "physics/geometry/shapes/shapes.h"
#include "physics/geometry/meshes/meshes.h"
#include "physics/collision/casting/casting.h"

#define TRACING_TIE 1.0e-5f

namespace physics {

	struct mesh_crossing {

		float fraction = 0.0f;
		bool front = false;
		int32_t face = MESHES_NONE;

	};

	bool tracing_ray ( const mesh& ground, const pose& at, stock::vector3 from, stock::vector3 way, ray_hit& out );

	void tracing_crossings ( const mesh& ground, const pose& at, stock::vector3 from, stock::vector3 way, stock::list < mesh_crossing >& out );

	bool tracing_sweep ( const shape& moving, const hull* form, const pose& start, stock::vector3 translation, const mesh& ground, const pose& at, ray_hit& out );

	float tracing_gap ( const shape& solid, const hull* form, const pose& place, const mesh& ground, const pose& at, float reach, stock::vector3& normal, bool& overlap );

	bool tracing_touches ( const shape& solid, const hull* form, const pose& place, const mesh& ground, const pose& at );

	bool tracing_closest ( const mesh& ground, const pose& at, stock::vector3 point, float reach, closest_found& out );

}