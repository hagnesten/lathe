#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "animation/rigs/rigs.h"

#define SKELETONS_NAME "Skeleton"
#define SKELETONS_DEPTH 64

namespace workshop {

	void skeletons_register ( action_registry& registry );

	void skeletons_sprites ( const world::world& in, world::entity root, stock::list < world::entity >& out );

	animation::rig_part skeletons_part ( const world::world& in, world::entity sprite );

	stock::text skeletons_bone_name ( const world::world& in, world::entity sprite );

	bool skeletons_create ( action_context& at, const action_values& given, action_result& out );

}