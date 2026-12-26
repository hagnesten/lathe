#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/drawing/drawing.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/rays/rays.h"
#include "gpu/resources/resources.h"
#include "graphics/eclipsing/steps/steps.h"
#include "graphics/traced/pools/pools.h"
#include "graphics/traced/sprouting/sprouting.h"

#define WALKING_RANKED 1024
#define WALKING_GROUPS_ACROSS 32768
#define WALKING_THING_CELLS 4
#define WALKING_LEVELS_MOST 16
#define WALKING_BUILDS_A_FRAME 512
#define WALKING_SORT_AGAIN 64
#define WALKING_CELLS_MOST 536870911ll

namespace graphics {

	struct walk_mesh {

		gpu::ray_mesh_desc from;
		pool_hole cells;
		uint32_t root = 0;
		uint32_t builds = 0;
		bool live = false;

	};

	struct walk_state {

		gpu::device on;
		bool used = false;
		eclipse_step steps [ static_cast < int32_t > ( sprout_step::COUNT ) ];
		pool_state cells;
		pool_hole scene;
		stock::list < walk_mesh > meshes;
		stock::list < int32_t > free;
		gpu::buffer boxes;
		gpu::buffer bounds;
		gpu::buffer keys [ 2 ];
		gpu::buffer counts;
		gpu::buffer sums;
		int64_t boxes_room = 0;
		int64_t bounds_room = 0;
		int64_t keys_room [ 2 ] = { };
		int64_t counts_room = 0;
		int64_t sums_room = 0;
		int32_t sorted = 0;
		int32_t builds = 0;
		stock::text problem;

	};

	extern const char* const walking_given_source;

	extern const char* const walking_own_source;

	const char* walking_source ( bool own );

	bool walking_begin ( walk_state& state, gpu::device on, bool own );

	void walking_end ( walk_state& state );

	void walking_turn ( walk_state& state );

	bool walking_full ( const walk_state& state );

	gpu::ray_mesh walking_make ( walk_state& state, const gpu::ray_mesh_desc& desc );

	void walking_drop ( walk_state& state, gpu::ray_mesh which );

	bool walking_build ( walk_state& state, gpu::commands list, gpu::ray_mesh which );

	bool walking_scene ( walk_state& state, gpu::commands list, gpu::ray_scene scene, const gpu::ray_item* items, int32_t count );

	void walking_bind ( const walk_state& state, gpu::ray_scene scene, gpu::bind_item& into );

	int64_t walking_nodes ( int64_t leaves );

	bool walking_room ( walk_state& state, int32_t count );

	bool walking_run ( walk_state& state, gpu::commands list, sprout_step step, const sprout_push& push, const eclipse_bound* bound, int64_t things );

	bool walking_clear ( walk_state& state, gpu::commands list );

	bool walking_sort ( walk_state& state, gpu::commands list, int32_t count );

	bool walking_grow ( walk_state& state, gpu::commands list, sprout_push push, int64_t leaves, uint32_t& root );

	void walking_back ( const float* place, float* out );

}