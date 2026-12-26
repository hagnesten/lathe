#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/names/names.h"
#include "gpu/drawing/drawing.h"
#include "gpu/rays/rays.h"
#include "graphics/instances/instances.h"
#include "graphics/repeats/repeats.h"
#include "graphics/traced/bending/bending.h"
#include "graphics/traced/pools/pools.h"
#include "graphics/traced/sheeting/sheeting.h"
#include "graphics/traced/walking/walking.h"

#define AROUND_ROW_BYTES 224
#define AROUND_LOOKS_MOST 254
#define AROUND_FIRST_ITEMS 256
#define AROUND_PAINTED 0.5f
#define AROUND_MOVED 1u
#define AROUND_CUT 2u
#define AROUND_FRONTS 1u
#define AROUND_POURS 2u
#define AROUND_WHOLE 4u
#define AROUND_WIND_SEEN 400.0f
#define AROUND_BLOWN_MOST 1024

namespace graphics {

	struct mesh_drawer;

	struct mesh_item;

	struct material_slot;

	struct solid_batch;

	struct around_row {

		mesh_instance made;
		uint32_t first_point = 0;
		uint32_t first_index = 0;
		uint32_t look = 0;
		uint32_t moved = 0;
		float matte [ 4 ] = { };
		float shone [ 4 ] = { };

	};

	static_assert ( sizeof ( around_row ) == AROUND_ROW_BYTES, "the shaders read fourteen float4 of a mirrored item" );

	struct around_look {

		gpu::bind_set set;
		int32_t paint = -1;
		bool pours = false;

	};

	struct around_state {

		pool_state pool;
		walk_state walk;
		bending_state bending;
		sheeting_state sheeting;
		gpu::ray_scene scene;
		int32_t room = 0;
		bool casting = false;
		uint32_t casters = 0;
		bool lacking = false;
		bool clear = false;
		bool glassy = false;
		bool cut = false;
		stock::list < gpu::ray_item > items;
		stock::list < around_row > rows;
		stock::list < around_look > looks;
		stock::list < uint64_t > nearness;
		stock::list < int32_t > blown;

	};

	bool around_begin ( around_state& state, gpu::device on, bool own );

	void around_end ( around_state& state );

	bool around_gather ( mesh_drawer& drawer, around_state& state, gpu::commands list, const float* eye, const double* origin, float reach, const solid_batch* standing, const mesh_item* items, int32_t count, uint32_t sees );

	bool around_casts ( mesh_drawer& drawer, around_state& state, const mesh_item& item );

	bool around_cuts ( mesh_drawer& drawer, const mesh_item& item );

	bool around_takes ( mesh_drawer& drawer, const around_state& state, const mesh_item& item );

	bool around_near ( const float* low, const float* high, const float* model, const float* eye, float reach );

	void around_solid ( mesh_drawer& drawer, const mesh_item& item, repeat_draw& out );

	stock::name around_material ( const repeat_draw& of, const solid_batch* standing, const mesh_item* items );

	bool around_sways ( const mesh_drawer& drawer, const material_slot* look, const mesh_instance& made, const float* eye, float& away );

	void around_winds ( mesh_drawer& drawer, around_state& state, const float* eye, const solid_batch* standing, const mesh_item* items );

	void around_kept ( mesh_drawer& drawer, const float* eye, const double* origin, float reach, const solid_batch& from, uint32_t layers, bool clear );

	bool around_clear_looks ( mesh_drawer& drawer, const solid_batch& from );

	bool around_bent ( mesh_drawer& drawer, around_state& state, gpu::commands list, const mesh_item& item, int32_t slot, const float* eye );

	bool around_shaped ( mesh_drawer& drawer, around_state& state, gpu::commands list, const mesh_item* item, stock::name material, const repeat_draw& of, pool_find& out );

	void around_put ( mesh_drawer& drawer, around_state& state, stock::name material, const repeat_draw& of, const pool_find& shape );

	bool around_sheet ( mesh_drawer& drawer, around_state& state, gpu::commands list, const mesh_item& item, const float* eye, float reach );

	void around_throws ( const mesh_drawer& drawer, stock::name material, const repeat_draw& of, around_row& row );

	int32_t around_look_of ( around_state& state, const repeat_draw& of );

	bool around_build ( around_state& state, gpu::commands list );

}