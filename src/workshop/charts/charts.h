#pragma once

#include "graphics/baked/baking/baking.h"
#include "graphics/baked/working/working.h"
#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "world/world/world.h"

#define CHARTS_FOLDER "light"

namespace workshop {

	struct charts_run {

		graphics::bake_job job;
		stock::text name;
		uint32_t scene = 0;

	};

	void charts_register ( action_registry& registry );

	bool charts_create ( action_context& at, const action_values& given, action_result& out );

	bool charts_mark ( action_context& at, const action_values& given, action_result& out );

	bool charts_bake ( action_context& at, const action_values& given, action_result& out );

	bool charts_stop ( action_context& at, const action_values& given, action_result& out );

	bool charts_file_fine ( const stock::text& file );

	stock::text charts_progress ( const charts_run& run );

	bool charts_keep ( document& doc, charts_run& run, action_result& out );

	bool charts_item ( world::world& in, world::entity one, const stock::vector3d& origin, graphics::mesh_item& out );

	void charts_marked ( world::world& in, uint32_t scene, stock::list < world::entity >& out );

	world::entity charts_find ( const document& doc );

	void charts_order ( world::world& in, const stock::list < world::entity >& marked, const lathe::bake_3d& bake, graphics::bake_order& out );

	bool charts_grid ( action_context& at, const action_values& given, action_result& out );

	void charts_grids ( world::world& in, uint32_t scene, stock::list < graphics::baked_grid >& out );

	stock::text charts_file ( const stock::text& root, const document& doc );

	bool charts_can_hold ( const world::world& in, world::entity one );

	int32_t charts_slot ( world::world& in, world::entity one, const stock::vector3d& origin, const graphics::mesh_light& light, const graphics::baked_light& made );

	int32_t charts_slots ( document& doc, const stock::list < world::entity >& marked, const graphics::baked_light& made );

}