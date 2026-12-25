#pragma once

#include "stock/essentials/integers/integers.h"
#include "code/loader/host/host.h"
#include "world/world/world.h"
#include "world/links/transforms/transforms.h"

#define GATHERING_CATCH 3.0f

namespace play {

	struct gathering_box {

		double left = 0.0;
		double right = 0.0;
		double bottom = 0.0;
		double top = 0.0;
		uint32_t held = 0;

	};

	bool gathering_read ( const world::world& in, world::entity one, lathe::gather_2d& out );

	gathering_box gathering_around ( world::world& in, uint32_t group );

	bool gathering_aim ( world::world& in, world::entity camera, float step, stock::vector3d& at );

	float gathering_height ( const world::world& in, world::entity camera, float height, float aspect );

}