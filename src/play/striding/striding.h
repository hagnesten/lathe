#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "world/world/world.h"
#include "world/cells/cells.h"
#include "physics/dynamics/space/space.h"
#include "physics/dynamics/queries/queries.h"
#include "animation/skeletal/shelf/shelf.h"
#include "animation/skeletal/striding/striding.h"
#include "play/characters/characters.h"

#define STRIDING_LANDED "step"

namespace play {

	void striding_tick ( world::world& in, float step, world::entity only = world::entity ( ), posed_sight* sight = nullptr );

	void striding_named ( const char* names, const animation::shelf_model& model, stock::list < int32_t >& out );

	animation::stride_rule striding_rule ( const lathe::legs_3d& kept );

	animation::stride_ground striding_ground ( const physics::space& space, const physics::query_filter& filter, const lathe::legs_3d& kept, const animation::stride_plan& plan, const animation::stride_body& body, stock::vector3 up, stock::vector3d at );

	bool striding_state_read ( const world::world& in, const lathe::legs_3d& kept, animation::stride_state& out );

	void striding_state_write ( world::world& in, world::entity one, const animation::stride_state& state );

}