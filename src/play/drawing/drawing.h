#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "world/links/transforms/transforms.h"
#include "code/loader/host/host.h"

#define DRAWING_SYSTEM "lathe_draw_shapes"
#define DRAWING_HEIGHT 10.0f
#define DRAWING_DEPTH 64

namespace play {

	struct drawing_camera {

		double x = 0.0;
		double y = 0.0;
		float height = DRAWING_HEIGHT;

	};

	struct drawing_item {

		world::entity one;
		world::placed_transform placed;
		uint64_t key = 0;

	};

	void drawing_add ( world::schedule& plan, code::module_output* output );

	void drawing_shapes ( world::system_context& context );

	world::placed_transform drawing_place ( const world::world& in, world::entity one );

	drawing_camera drawing_find_camera ( world::world& in );

	float drawing_turn ( const stock::quaternion& rotation );

	lathe::shape drawing_shape ( const world::world& in, const drawing_item& item, const drawing_camera& camera, float width, float height );

}