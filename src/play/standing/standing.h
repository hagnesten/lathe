#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "code/loader/host/host.h"
#include "play/tiling/tiling.h"
#include "world/world/world.h"
#include "world/patterns/patterns.h"
#include "world/schedule/schedule.h"

#define STANDING_MOST 65536

namespace play {

	struct standing_patch {

		world::entity map;
		int32_t x = 0;
		int32_t y = 0;
		int32_t end_x = 0;
		int32_t end_y = 0;

	};

	struct standing_work {

		world::system_context* context = nullptr;
		const code::module_output* output = nullptr;
		stock::table < uint64_t, int32_t > kept;
		stock::list < stock::text > told;
		int32_t count = 0;

	};

	uint64_t standing_key ( world::entity map, int32_t x, int32_t y );

	bool standing_away ( const world::world& in );

	void standing_tell ( const standing_work& work, const char* words, const char* name );

	void standing_fresh ( world::world& in, stock::list < standing_patch >& out );

	void standing_sort ( standing_work& work, const stock::list < standing_patch >& patches );

	void standing_place ( standing_work& work, const tiling_map& map, const world::placed_transform& placed, const world::pattern_entry& entry, const lathe::tile_object_2d& object );

	void standing_fill ( standing_work& work, const standing_patch& patch );

	void standing_run ( world::system_context& context, stock::list < standing_patch >& patches );

}