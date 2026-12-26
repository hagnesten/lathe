#pragma once

#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/names/names.h"
#include "stock/strings/text/text.h"
#include "gpu/device/device.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"
#include "graphics/paints/paints.h"

#define HERDING_BUILT_IN "built-in rows.shade"
#define HERDING_MOST 16
#define HERDING_ROWS_MOST 1048576
#define HERDING_ROW_BYTES_MOST 256
#define HERDING_BYTES_MOST 134217728
#define HERDING_GIVEN_MOST 65536
#define HERDING_GROUP 64
#define HERDING_KNOBS 48

namespace graphics {

	struct mesh_drawer;

	extern const char* const herding_shader_head;

	extern const char* const herding_shader_source;

	extern const char* const herding_clear_source;

	struct herd_item {

		stock::name name;
		stock::name file;
		float own [ 4 ] = { };
		int32_t rows = 1024;
		float rate = 60.0f;
		stock::list < float > given;

	};

	struct herd_slot {

		herd_item asked;
		paint_program program;
		gpu::shader code;
		gpu::bind_layout layouts [ 4 ];
		gpu::pipeline pipeline;
		gpu::buffer rows [ 2 ];
		gpu::buffer given;
		gpu::bind_set set;
		int32_t row_bytes = 0;
		int32_t given_room = 0;
		uint64_t given_key = 0;
		double time = 0.0;
		int64_t steps = 0;
		int32_t idle = 0;

	};

	struct herd_knobs {

		float own [ 4 ] = { };
		float time = 0.0f;
		float step = 0.0f;
		uint32_t count = 0;
		uint32_t rows = 0;
		uint32_t given = 0;
		uint32_t spare [ 3 ] = { };

	};

	static_assert ( sizeof ( herd_knobs ) == HERDING_KNOBS );

	struct herd_state {

		stock::list < herd_slot > slots;
		gpu::shader clear;
		gpu::bind_layout layouts [ 4 ];
		gpu::pipeline clear_pipeline;
		int32_t clear_binding = 0;
		gpu::buffer blank;
		bool tried = false;

	};

	bool herding_read ( void* context, const char* name, const char* from, stock::text& path, stock::text& source );

	bool herding_compile ( const stock::text& root, const stock::text& code, paint_program& out );

	int32_t herding_row_bytes ( const paint_program& of );

	bool herding_begin ( mesh_drawer& drawer );

	gpu::pipeline herding_pipeline ( const mesh_drawer& drawer, gpu::shader code, const gpu::bind_layout* layouts, const char* name );

	void herding_fill ( mesh_drawer& drawer, herd_slot& into );

	void herding_code_drop ( const mesh_drawer& drawer, herd_slot& which );

	void herding_drop ( mesh_drawer& drawer, herd_slot& which );

	void herding_forget ( mesh_drawer& drawer, herd_slot& which );

	herd_slot* herding_place ( mesh_drawer& drawer, const herd_item& asked );

	void herding_take ( mesh_drawer& drawer, const herd_item& item, double time );

	bool herding_clear ( mesh_drawer& drawer, gpu::commands list, gpu::buffer which );

	bool herding_make ( mesh_drawer& drawer, gpu::commands list, herd_slot& into );

	bool herding_give ( mesh_drawer& drawer, gpu::commands list, herd_slot& into );

	bool herding_step ( gpu::commands list, herd_slot& at );

	bool herding_run ( mesh_drawer& drawer, gpu::commands list );

	gpu::buffer herding_found ( mesh_drawer& drawer, const stock::text& path, int32_t row_bytes );

	int64_t herding_bytes ( const mesh_drawer& drawer, gpu::buffer which, int32_t row_bytes );

	int32_t herding_reload ( mesh_drawer& drawer, const stock::text& path );

	void herding_end ( mesh_drawer& drawer );

}