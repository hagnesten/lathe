#pragma once

#include "stock/essentials/integers/integers.h"
#include "world/world/world.h"
#include "animation/skeletal/animators/animators.h"
#include "animation/skeletal/roving/roving.h"

namespace play {

	void roving_tick ( world::world& in, float step );

	const animation::shelf_roving* roving_of ( const world::world& in, world::entity one );

	animation::rove_ask roving_ask ( const world::world& in, world::entity one, const animation::shelf_roving& kept, const animation::animator_input& input, stock::vector3 wanted );

	bool roving_ending ( const animation::shelf_roving& kept, int32_t frame, const animation::animator_input& input );

	void roving_take ( const animation::shelf_roving& kept, const animation::rove_pick& picked, animation::animator_input& input );

}