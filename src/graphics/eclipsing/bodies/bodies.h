#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/device/device.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"
#include "graphics/instances/instances.h"
#include "graphics/repeats/repeats.h"
#include "graphics/sampling/sampling.h"
#include "graphics/solids/solids.h"
#include "graphics/eclipsing/sending/sending.h"
#include "graphics/eclipsing/sifting/sifting.h"

#define BODIES_ROW_FLOATS 28
#define BODIES_FAR 1000000.0f
#define BODIES_SERIAL 1u

namespace graphics {

	struct mesh_drawer;

	struct mesh_item;

	extern const char* const bodies_deep_source;

	struct body_box {

		float low [ 3 ] = { };
		float high [ 3 ] = { };

	};

	struct body_row {

		float axes [ 3 ] [ 4 ] = { };
		float middle [ 4 ] = { };
		float spare [ 3 ] [ 4 ] = { };

	};

	static_assert ( sizeof ( body_row ) == BODIES_ROW_FLOATS * 4, "the culling steps read rows of this size" );

	struct body_sent {

		sent_rows rows;
		sent_rows spots;
		sent_rows order;
		sent_rows about;
		sent_rows made;

	};

	struct body_state {

		gpu::device on;
		gpu::shader vertex;
		sampled_pipeline deep;
		repeat_state groups;
		sift_table table;
		stock::list < body_row > rows;
		stock::list < sift_spot > spots;
		stock::list < sift_entry > order;
		stock::list < bool > walls;
		stock::list < int32_t > singles;
		stock::list < mesh_instance > made;
		eclipse_bound made_from;
		gpu::buffer placed;
		int64_t placed_room = 0;
		body_box boxes [ SOLIDS_COUNT ];
		int32_t solids = 0;
		bool walled = false;
		bool begun = false;

	};

	bool bodies_begin ( mesh_drawer& drawer, stock::text& problem );

	void bodies_end ( body_state& state );

	void bodies_row ( const float* model, const float* low, const float* high, float reach, body_row& out, float& radius );

	void bodies_ball ( const float* middle, float radius, body_row& out );

	float bodies_reach ( const mesh_drawer& drawer, const mesh_item& item );

	bool bodies_wall ( const mesh_drawer& drawer, const mesh_item* items, const repeat_draw& of );

	void bodies_solids ( mesh_drawer& drawer, const mesh_item* items, int32_t count );

	bool bodies_groups ( mesh_drawer& drawer, const mesh_item* items, int32_t count );

	void bodies_single ( body_state& state, int32_t item, const body_row& row, float radius, int32_t first_index, int32_t index_count );

	void bodies_sheets ( mesh_drawer& drawer, const mesh_item* items, int32_t count );

	void bodies_pictures ( mesh_drawer& drawer, const mesh_item* items, int32_t count );

	void bodies_skinned ( mesh_drawer& drawer, const mesh_item* items, int32_t count );

	bool bodies_gather ( mesh_drawer& drawer, gpu::commands list, const mesh_item* items, int32_t count, body_sent& into );

	void bodies_drop ( gpu::device on, body_sent& of );

	bool bodies_place ( mesh_drawer& drawer, gpu::commands list, sift_view& into, sift_part part );

	bool bodies_deepen ( mesh_drawer& drawer, gpu::commands list, const sift_view& from, const float* constants, sift_part part );

	bool bodies_run ( const mesh_drawer& drawer, gpu::commands list, const sift_view& from, sift_part part, int32_t first, int32_t count );

	bool bodies_draw ( mesh_drawer& drawer, gpu::commands list, const mesh_item* items, bool solids );

	bool bodies_draw_one ( mesh_drawer& drawer, gpu::commands list, int32_t item, int32_t which, int32_t index_count, int32_t first_index, int32_t slot, gpu::buffer instances, int64_t offset, int32_t stride, int32_t written );

}