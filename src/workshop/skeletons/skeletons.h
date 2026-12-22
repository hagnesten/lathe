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

	bool skeletons_bones ( document& doc, uint64_t holder, const stock::list < animation::rig_part >& parts, const stock::list < stock::text >& names, stock::list < uint64_t >& bone_ids, stock::text& why );

	bool skeletons_skins ( document& doc, const stock::list < animation::rig_part >& parts, const stock::list < uint64_t >& sprite_ids, const stock::list < uint64_t >& bone_ids, bool blend, uint32_t columns, uint32_t rows, stock::text& why );

	bool skeletons_create ( action_context& at, const action_values& given, action_result& out );

}