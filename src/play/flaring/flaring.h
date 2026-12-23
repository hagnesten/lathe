#pragma once

#include "stock/containers/list/list.h"
#include "graphics/flares/flares.h"
#include "play/drawing/drawing.h"
#include "sdk/lathe/lathe.h"
#include "world/world/world.h"

namespace play {

	float flaring_faced ( const lathe::light_3d& light, stock::vector3 toward, stock::vector3 to_eye );

	void flaring_gather ( world::world& in, const drawing_eye& eye, stock::list < graphics::flare_item >& out, graphics::flare_screen& screen );

}