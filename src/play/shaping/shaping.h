#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "world/world/world.h"
#include "animation/skeletal/skeletons/skeletons.h"
#include "play/characters/characters.h"

namespace play {

	void shaping_gather ( world::world& in, stock::list < world::entity >& out );

	bool shaping_pose ( const world::world& in, world::entity one, float time, animation::pose& posed );

	void shaping_tick ( world::world& in, world::entity only = world::entity ( ), posed_sight* sight = nullptr );

}