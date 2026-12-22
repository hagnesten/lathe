#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "stock/math/transforms/transforms.h"
#include "world/world/world.h"
#include "animation/skeletal/ragdolls/ragdolls.h"
#include "animation/skeletal/shelf/shelf.h"

#define DOLL_LINES_REACH 1.4f
#define DOLL_LINES_LEAST 0.08f

namespace play {

	struct doll_sketch {

		stock::vector3d origin;
		stock::list < stock::transform > joints;
		stock::list < stock::transform > bodies;

	};

	bool doll_lines_stand ( const world::world& in, world::entity one, const animation::shelf_model& model, const animation::ragdoll_plan& plan, doll_sketch& out );

	void doll_lines_shape ( const animation::ragdoll_plan& plan, const doll_sketch& at, int32_t part, stock::list < stock::vector3d >& out );

	void doll_lines_limits ( const animation::ragdoll_plan& plan, const doll_sketch& at, int32_t part, stock::list < stock::vector3d >& out );

	bool doll_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out );

}