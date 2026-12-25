#pragma once

#include "graphics/baked/baking/baking.h"
#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "world/world/world.h"

#define CHARTS_FOLDER "light"

namespace workshop {

	void charts_register ( action_registry& registry );

	bool charts_create ( action_context& at, const action_values& given, action_result& out );

	bool charts_mark ( action_context& at, const action_values& given, action_result& out );

	bool charts_bake ( action_context& at, const action_values& given, action_result& out );

	bool charts_item ( world::world& in, world::entity one, const stock::vector3d& origin, graphics::mesh_item& out );

	world::entity charts_find ( const document& doc );

	void charts_order ( world::world& in, const stock::list < world::entity >& marked, const lathe::bake_3d& bake, graphics::bake_order& out );

	stock::text charts_file ( const stock::text& root, const document& doc );

	int32_t charts_slots ( document& doc, const stock::list < world::entity >& marked, const graphics::baked_light& made );

}