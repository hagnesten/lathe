#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "gpu/drawing/drawing.h"
#include "gpu/rays/rays.h"
#include "gpu/resources/resources.h"

#define POOLS_POINT_BYTES 56
#define POOLS_POINT_PAIRS 7
#define POOLS_FIRST_ROOM 65536
#define POOLS_REST_FRAMES 240
#define POOLS_TRIANGLES_A_FRAME 1000000

namespace graphics {

	struct walk_state;

	struct pool_hole {

		int64_t first = 0;
		int64_t count = 0;

	};

	struct pool_side {

		gpu::buffer data;
		int64_t room = 0;
		int64_t unit = 0;
		stock::list < pool_hole > holes;

	};

	struct pool_shape {

		int32_t first_index = 0;
		int32_t index_count = 0;
		gpu::ray_mesh mesh;

	};

	struct pool_block {

		gpu::buffer points;
		gpu::buffer indices;
		pool_hole points_at;
		pool_hole indices_at;
		uint64_t used = 0;
		stock::list < pool_shape > shapes;

	};

	struct pool_state {

		gpu::device on;
		pool_side points;
		pool_side indices;
		stock::list < pool_block > blocks;
		uint64_t frame = 0;
		int64_t triangles = 0;
		walk_state* walk = nullptr;

	};

	struct pool_find {

		gpu::ray_mesh mesh;
		uint32_t first_point = 0;
		uint32_t first_index = 0;
		bool moved = false;

	};

	void pools_begin ( pool_state& state, gpu::device on );

	void pools_end ( pool_state& state );

	void pools_turn ( pool_state& state );

	bool pools_take ( pool_state& state, gpu::commands list, gpu::buffer points, gpu::buffer indices, int32_t first_index, int32_t index_count, pool_find& out );

	bool pools_carve ( pool_state& state, gpu::commands list, pool_side& side, gpu::buffer from, pool_hole& out );

	bool pools_room ( pool_state& state, gpu::commands list, pool_side& side, int64_t count, pool_hole& out );

	bool pools_grow ( pool_state& state, gpu::commands list, pool_side& side, int64_t least );

	void pools_give ( pool_side& side, const pool_hole& back );

	void pools_drop ( pool_state& state, pool_block& which );

}