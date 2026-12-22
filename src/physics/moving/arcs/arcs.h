#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/positions/positions.h"
#include "stock/math/quaternions/quaternions.h"
#include "physics/geometry/shapes/shapes.h"
#include "physics/dynamics/space/space.h"
#include "physics/dynamics/queries/queries.h"

#define ARCS_ROUNDS 48
#define ARCS_SKIN 0.001
#define ARCS_NEAR 0.00005
#define ARCS_ALONG 0.00001

namespace physics {

	struct arc {

		stock::vector3d from;
		stock::vector3d velocity;
		stock::vector3d pull;
		double time = 0.0;

	};

	struct arc_hit {

		bool hit = false;
		int32_t body = SPACE_NONE;
		uint64_t key = 0;
		double time = 0.0;
		stock::vector3 point;
		stock::vector3 normal;

	};

	stock::vector3d arcs_place ( const arc& of, double time );

	stock::vector3d arcs_velocity ( const arc& of, double time );

	bounds arcs_bounds ( const arc& of );

	bool arcs_reach ( double gap, double speed, double pull, double& time );

	bool arcs_cast_body ( const arc& of, const proxy& moving, const pose& held, const proxy& target, const pose& at, const mesh_face* face, arc_hit& out );

	bool arcs_cast_mesh ( const arc& of, const proxy& moving, const pose& held, const bounds& path, const mesh& target, const pose& at, arc_hit& out );

	bool arcs_cast ( const space& in, const arc& of, const shape& moving, const hull* moving_hull, stock::quaternion turned, const query_filter& filter, arc_hit& out );

}