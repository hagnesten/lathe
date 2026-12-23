#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/actions/actions.h"
#include "workshop/stamps/stamps.h"
#include "world/world/world.h"

#define TILES_FILL_MOST 1048576
#define TILES_RECT_MOST 1048576

namespace workshop {

	void tiles_register ( action_registry& registry );

	world::entity tiles_map ( action_context& at, const action_values& given, action_result& out, uint64_t& id );

	bool tiles_whole ( const action_values& given, const char* name, int64_t fallback, int64_t& out );

	bool tiles_paint ( action_context& at, const action_values& given, action_result& out );

	bool tiles_fill ( action_context& at, const action_values& given, action_result& out );

	bool tiles_rules ( action_context& at, const action_values& given, action_result& out );

	bool tiles_pick ( action_context& at, const action_values& given, action_result& out );

	bool tiles_tool_paint ( action_context& at, const action_values& given, action_result& out );

	bool tiles_tool_erase ( action_context& at, const action_values& given, action_result& out );

	bool tiles_tool_fill ( action_context& at, const action_values& given, action_result& out );

	bool tiles_tool_set ( action_context& at, int32_t tool, action_result& out );

	int32_t tiles_flood ( world::world& in, world::entity one, int32_t x, int32_t y, const tile_source& source );

	int32_t tiles_line ( world::world& in, world::entity one, int32_t from_x, int32_t from_y, int32_t to_x, int32_t to_y, const tile_source& source );

}