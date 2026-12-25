#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "physics/geometry/shapes/shapes.h"
#include "play/drawing/drawing.h"
#include "play/tiling/tiling.h"
#include "world/world/world.h"
#include "world/links/transforms/transforms.h"

#define SHADOWING_ROUND_SIDES 16
#define SHADOWING_CASTERS_MOST 16384

namespace play {

	void shadowing_outlines ( world::world& in, const drawing_frame& frame, stock::list < float >& points, stock::list < int32_t >& counts );

	uint32_t shadowing_source ( const world::world& in, world::entity one );

	void shadowing_tiles ( const world::world& in, world::entity one, const world::placed_transform& placed, const drawing_frame& frame, stock::list < float >& points, stock::list < int32_t >& counts );

	void shadowing_solids ( const stock::list < tiling_solid >& solids, const world::placed_transform& placed, const drawing_frame& frame, stock::list < float >& points, stock::list < int32_t >& counts );

	void shadowing_drawn ( const world::world& in, world::entity one, const world::placed_transform& placed, const drawing_frame& frame, stock::list < float >& points, stock::list < int32_t >& counts );

	void shadowing_corners ( const world::placed_transform& placed, const drawing_frame& frame, const stock::vector2* corners, int32_t count, stock::list < float >& points, stock::list < int32_t >& counts );

	int32_t shadowing_form ( const physics::shape& form, stock::vector2* out );

}