#pragma once

#include "graphics/living/living.h"
#include "stock/containers/list/list.h"
#include "world/world/world.h"

namespace play {

	void livening_gather ( world::world& in, stock::list < graphics::living_item >& out );

}