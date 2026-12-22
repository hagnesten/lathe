#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/positions/positions.h"
#include "world/world/world.h"
#include "graphics/canvas/canvas.h"

namespace play {

	void pixeling_gather ( world::world& in, const stock::vector3d& origin, uint32_t sees, graphics::scene_view& out );

}