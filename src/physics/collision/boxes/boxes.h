#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"
#include "physics/geometry/frames/frames.h"
#include "physics/collision/manifolds/manifolds.h"

#define BOXES_PARALLEL 2.5e-5f

namespace physics {

	struct box_view {

		float held [ 3 ] = { };
		float other [ 3 ] = { };
		float turn [ 3 ] [ 3 ] = { };
		float reach [ 3 ] [ 3 ] = { };
		float center [ 3 ] = { };

	};

	struct box_axis {

		int32_t first = -1;
		int32_t second = -1;
		float separation = -FRAMES_HUGE;

	};

	box_view boxes_view ( stock::vector3 half_a, const pose& at_a, stock::vector3 half_b, const pose& at_b );

	box_view boxes_swap ( const box_view& of );

	box_axis boxes_faces ( const box_view& of );

	box_axis boxes_edges ( const box_view& of );

	void boxes_collide ( stock::vector3 half_a, const pose& at_a, stock::vector3 half_b, const pose& at_b, float margin, collide_room& room, manifold& out );

	void boxes_edge ( const box_view& of, const box_axis& best, const pose& at, manifold& out );

	void boxes_face ( const box_view& of, int32_t axis, bool from_b, const pose& at, float margin, collide_room& room, manifold& out );

}