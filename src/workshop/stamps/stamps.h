#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/actions/actions.h"
#include "workshop/brushes/brushes.h"
#include "play/tiling/tiling.h"
#include "play/tilework/tilework.h"
#include "world/world/world.h"

namespace workshop {

	struct tile_source {

		uint32_t tile = 1;
		const play::tilework_stamp* stamp = nullptr;
		bool scatter = false;
		int32_t from_x = 0;
		int32_t from_y = 0;

	};

	void stamps_register ( action_registry& registry );

	tile_source stamps_source ( const tile_brush& brush );

	int32_t stamps_block ( int32_t at, int32_t from, int32_t size );

	void stamps_corner ( const play::tiling_map& map, const play::tilework_stamp& stamp, int32_t& x, int32_t& y );

	uint32_t stamps_value ( const tile_source& source, int32_t x, int32_t y );

	int32_t stamps_dab ( world::world& in, world::entity one, int32_t x, int32_t y, const tile_source& source );

	int32_t stamps_lay ( world::world& in, world::entity one, int32_t x, int32_t y, const play::tilework_stamp& stamp );

	bool stamps_copy ( const play::tiling_map& map, int32_t x, int32_t y, int32_t width, int32_t height, play::tilework_stamp& out );

	bool stamps_sheet ( const play::tiling_map& map, uint32_t tile, int32_t across, int32_t down, play::tilework_stamp& out );

	void stamps_hold ( tile_brush& brush, const play::tilework_stamp& stamp );

	bool stamps_rules ( action_context& at, const action_values& given, action_result& out, world::entity& one, play::tiling_map& map, stock::text& full );

	const play::tilework_stamp* stamps_named ( const play::tiling_map& map, const action_values& given, action_result& out );

	bool stamps_file ( const stock::text& full, stock::list < uint8_t >& bytes, action_result& out );

	bool stamps_take ( action_context& at, const action_values& given, action_result& out );

	bool stamps_keep ( action_context& at, const action_values& given, action_result& out );

	bool stamps_use ( action_context& at, const action_values& given, action_result& out );

	bool stamps_place ( action_context& at, const action_values& given, action_result& out );

	bool stamps_drop ( action_context& at, const action_values& given, action_result& out );

	bool stamps_scatter ( action_context& at, const action_values& given, action_result& out );

	bool stamps_tool ( action_context& at, const action_values& given, action_result& out );

}