#pragma once

#include "graphics/herding/herding.h"
#include "graphics/living/living.h"
#include "stock/containers/list/list.h"
#include "world/world/world.h"

namespace play {

	void livening_gather ( world::world& in, stock::list < graphics::living_item >& out );

	void livening_herds ( world::world& in, stock::list < graphics::herd_item >& out );

}