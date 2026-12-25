#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"
#include "graphics/canvas/canvas.h"
#include "play/solids/solids.h"
#include "world/world/world.h"
#include "world/queries/queries.h"

namespace play {

	struct still_models_pass {

		solids_parents parents;
		bool known = false;

	};

	bool still_models_table ( const world::world& in, const world::table& rows );

	uint32_t still_models_stamp ( const world::world& in, const world::table& rows, const world::table_chunk& place );

	void still_models_fill ( world::world& in, const world::query_chunk& chunk, graphics::model_block& out );

	const graphics::model_block& still_models_block ( world::world& in, const world::query_chunk& chunk, still_models_pass& pass, graphics::model_batch& kept );

	void still_models_put ( const graphics::model_block& from, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::mesh_item >& out );

}