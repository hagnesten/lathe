#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "gpu/drawing/drawing.h"
#include "gpu/rays/rays.h"
#include "graphics/sheets/sheets.h"
#include "graphics/traced/pools/pools.h"

#define SHEETING_TRIANGLES_A_FRAME 2000000

namespace graphics {

	struct sheeting_shape {

		int32_t first_index = 0;
		int32_t index_count = 0;
		bool built = false;
		gpu::ray_mesh mesh;

	};

	struct sheeting_body {

		uint64_t key = 0;
		uint64_t used = 0;
		uint64_t filled = 0;
		int64_t points = 0;
		int64_t corners = 0;
		uint32_t pool_points = 0;
		uint32_t pool_indices = 0;
		pool_hole points_at;
		pool_hole indices_at;
		stock::list < sheeting_shape > shapes;

	};

	struct sheeting_state {

		gpu::device on;
		stock::list < sheeting_body > bodies;
		int64_t triangles = 0;
		int32_t filled = 0;

	};

	void sheeting_begin ( sheeting_state& state, gpu::device on );

	void sheeting_end ( sheeting_state& state, pool_state& pool );

	void sheeting_turn ( sheeting_state& state, pool_state& pool );

	void sheeting_keep ( sheeting_state& state, const pool_state& pool, uint64_t key );

	void sheeting_clear ( sheeting_state& state, pool_state& pool, sheeting_body& which );

	int32_t sheeting_find ( const sheeting_state& state, const pool_state& pool, uint64_t key, int64_t points, int64_t corners );

	int32_t sheeting_body_of ( sheeting_state& state, pool_state& pool, gpu::commands list, const mesh_sheet& sheet, const sheet_place& from );

	bool sheeting_take ( sheeting_state& state, pool_state& pool, gpu::commands list, const mesh_sheet& sheet, const sheet_place& from, int32_t first_index, int32_t index_count, pool_find& out );

}