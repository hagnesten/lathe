#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/resources/resources.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/drawing/drawing.h"
#include "graphics/paints/paints.h"

#define SHIFTING_BUILT_IN "built-in moving.shade"
#define SHIFTING_MOST 64
#define SHIFTING_POINTS_LEAST 65536
#define SHIFTING_POINTS_MOST 1000000
#define SHIFTING_POINT_BYTES 56
#define SHIFTING_GROUP 64
#define SHIFTING_KNOBS 64
#define SHIFTING_STEP 0.002f

namespace graphics {

	struct mesh_drawer;

	struct mesh_item;

	struct material_slot;

	extern const char* const shifting_shader_head;

	extern const char* const shifting_shader_source;

	struct shift_slot {

		stock::text file;
		paint_program program;
		gpu::shader code;
		gpu::bind_layout layouts [ 4 ];
		gpu::pipeline pipeline;

	};

	struct shift_look {

		stock::name material;
		gpu::buffer values;
		int32_t room = 0;
		uint64_t key = 0;
		uint64_t used = 0;

	};

	struct shift_spot {

		uint64_t key = 0;
		int64_t offset = 0;

	};

	struct shift_knobs {

		uint32_t from = 0;
		uint32_t count = 0;
		uint32_t into = 0;
		float step = 0.0f;
		float middle [ 3 ] = { };
		float time = 0.0f;
		float own [ 4 ] = { };
		float spare [ 4 ] = { };

	};

	static_assert ( sizeof ( shift_knobs ) == SHIFTING_KNOBS );

	struct shift_state {

		stock::list < shift_slot > slots;
		stock::list < shift_look > looks;
		stock::list < shift_spot > spots;
		gpu::buffer points;
		int64_t room = 0;
		int64_t used = 0;
		float time = 0.0f;
		int32_t moved = 0;

	};

	bool shifting_read ( void* context, const char* name, const char* from, stock::text& path, stock::text& source );

	bool shifting_compile ( const stock::text& root, const stock::text& code, paint_program& out );

	void shifting_add ( const paint_program& from, paint_program& into );

	void shifting_clear ( mesh_drawer& drawer, shift_slot& which );

	void shifting_fill ( mesh_drawer& drawer, shift_slot& into );

	int32_t shifting_file ( mesh_drawer& drawer, const models::material& look );

	void shifting_gather ( mesh_drawer& drawer, const material_slot& look );

	const material_slot* shifting_moves ( const mesh_drawer& drawer, stock::name material );

	uint64_t shifting_key ( const mesh_drawer& drawer, const mesh_item& item );

	float shifting_reach ( const mesh_drawer& drawer, stock::name material );

	int64_t shifting_wanted ( mesh_drawer& drawer, const mesh_item* items, int32_t count );

	bool shifting_turn ( mesh_drawer& drawer, int64_t wanted );

	gpu::buffer shifting_values ( mesh_drawer& drawer, gpu::commands list, const material_slot& from, const paint_program& program );

	gpu::bind_set shifting_look_set ( mesh_drawer& drawer, gpu::commands list, const material_slot& from, const shift_slot& slot );

	bool shifting_one ( mesh_drawer& drawer, gpu::commands list, const mesh_item& item, int32_t file, bool bound, const material_slot& look );

	bool shifting_run ( mesh_drawer& drawer, gpu::commands list, const mesh_item* items, int32_t count, float time );

	void shifting_find ( const mesh_drawer& drawer, const mesh_item& item, bool bound, gpu::buffer& buffer, int64_t& offset );

	int32_t shifting_reload ( mesh_drawer& drawer, const stock::text& path );

	void shifting_end ( mesh_drawer& drawer );

}