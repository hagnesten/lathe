#pragma once

#include "stock/essentials/integers/integers.h"
#include "world/world/world.h"
#include "world/queries/queries.h"
#include "world/links/transforms/transforms.h"
#include "graphics/batches/batches.h"

namespace play {

	struct solids_parents {

		uint32_t stamp = 0;
		bool recent = false;

	};

	int32_t solids_gather ( world::world& in, graphics::solid_batch& kept );

	void solids_placed ( const world::world& in, const world::table& rows, const world::table_chunk& place, uint32_t& stamp, bool& recent );

	solids_parents solids_parents_read ( const world::world& in );

	void solids_fill ( const world::world& in, const world::query_chunk& chunk, bool plain, graphics::solid_block& out );

	world::placed_transform solids_place ( const world::world& in, const world::table& rows, const world::query_chunk& chunk, int32_t row );

}