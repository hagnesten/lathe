#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "play/spatial/air/air.h"
#include "play/spatial/walls/walls.h"
#include "workshop/actions/actions.h"
#include "world/world/world.h"

namespace workshop {

	void echoing_register ( action_registry& registry );

	bool echoing_create ( action_context& at, const action_values& given, action_result& out );

	bool echoing_bake ( action_context& at, const action_values& given, action_result& out );

	void echoing_points ( const world::world& in, uint32_t scene, int32_t type, stock::list < world::entity >& out );

	void echoing_bake_one ( document& doc, world::entity one, const play::walls& between, const play::air& around );

}