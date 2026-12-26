#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "graphics/lighting/lighting.h"
#include "physics/geometry/shapes/shapes.h"
#include "play/drawing/drawing.h"
#include "play/tiling/tiling.h"
#include "world/world/world.h"
#include "world/links/transforms/transforms.h"

#define SHADOWING_ROUND_SIDES 16
#define SHADOWING_CASTERS_MOST 16384

namespace play {

	struct shadowing_reach {

		double low_x = 0.0;
		double low_y = 0.0;
		double high_x = 0.0;
		double high_y = 0.0;

	};

	void shadowing_outlines ( world::world& in, const drawing_frame& frame, stock::list < float >& points, stock::list < int32_t >& counts, const shadowing_reach* reach = nullptr );

	bool shadowing_reached ( const stock::list < graphics::flat_light >& lamps, const drawing_frame& frame, shadowing_reach& out );

	bool shadowing_range ( const tiling_map& map, const world::placed_transform& placed, const shadowing_reach& reach, tiling_range& out );

	uint32_t shadowing_source ( const world::world& in, world::entity one );

	void shadowing_tiles ( const world::world& in, world::entity one, const world::placed_transform& placed, const drawing_frame& frame, stock::list < float >& points, stock::list < int32_t >& counts, const shadowing_reach* reach = nullptr );

	void shadowing_solids ( const stock::list < tiling_solid >& solids, const world::placed_transform& placed, const drawing_frame& frame, stock::list < float >& points, stock::list < int32_t >& counts );

	void shadowing_drawn ( const world::world& in, world::entity one, const world::placed_transform& placed, const drawing_frame& frame, stock::list < float >& points, stock::list < int32_t >& counts );

	void shadowing_corners ( const world::placed_transform& placed, const drawing_frame& frame, const stock::vector2* corners, int32_t count, stock::list < float >& points, stock::list < int32_t >& counts );

	int32_t shadowing_form ( const physics::shape& form, stock::vector2* out );

}