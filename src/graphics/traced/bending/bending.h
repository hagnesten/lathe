#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/drawing/drawing.h"
#include "gpu/rays/rays.h"
#include "graphics/traced/blowing/blowing.h"
#include "graphics/traced/pools/pools.h"

#define BENDING_BUFFERS 4
#define BENDING_GROUP 64
#define BENDING_TRIANGLES_A_FRAME 2000000

namespace graphics {

	extern const char* const bending_source;

	struct bend_from {

		int32_t slot = -1;
		uint64_t key = 0;
		gpu::buffer points;
		int64_t points_at = 0;
		int64_t count = 0;
		gpu::buffer bones;
		gpu::buffer joints;
		int32_t first_joint = 0;
		bool blows = false;
		blowing_knobs blown;

	};

	struct bend_shape {

		int32_t first_index = 0;
		int32_t index_count = 0;
		uint32_t points = 0;
		uint32_t indices = 0;
		uint64_t key = 0;
		gpu::ray_mesh mesh;

	};

	struct bend_body {

		int32_t slot = -1;
		uint32_t bones = 0;
		uint64_t key = 0;
		uint64_t used = 0;
		uint64_t posed = 0;
		pool_hole points_at;
		stock::list < bend_shape > shapes;

	};

	struct bend_corners {

		uint32_t from = 0;
		uint64_t used = 0;
		pool_hole at;

	};

	struct bending_state {

		gpu::device on;
		gpu::shader code;
		gpu::bind_layout layouts [ 4 ];
		gpu::pipeline pipeline;
		int32_t bindings [ BENDING_BUFFERS ] = { };
		blowing_state blowing;
		stock::list < bend_body > bodies;
		stock::list < bend_corners > corners;
		int64_t triangles = 0;
		int32_t bent = 0;
		stock::text problem;

	};

	bool bending_begin ( bending_state& state, gpu::device on );

	void bending_end ( bending_state& state, pool_state& pool );

	void bending_turn ( bending_state& state, pool_state& pool );

	void bending_drop ( bending_state& state, pool_state& pool, bend_body& which );

	int32_t bending_body ( bending_state& state, pool_state& pool, gpu::commands list, const bend_from& from );

	bool bending_run ( bending_state& state, pool_state& pool, gpu::commands list, const bend_from& from, const bend_body& into );

	bool bending_corners ( bending_state& state, pool_state& pool, gpu::commands list, gpu::buffer from, int64_t& first );

	bool bending_shape ( bending_state& state, pool_state& pool, gpu::commands list, int32_t body, gpu::buffer indices, int32_t first_index, int32_t index_count, pool_find& out );

}