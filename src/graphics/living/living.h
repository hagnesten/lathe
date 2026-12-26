#pragma once

#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/names/names.h"
#include "stock/strings/text/text.h"
#include "gpu/device/device.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"
#include "graphics/paints/paints.h"
#include "shade/program/program.h"

#define LIVING_BUILT_IN "built-in live.shade"
#define LIVING_PREFIX "live:"
#define LIVING_MOST 16
#define LIVING_SIDE_LEAST 8
#define LIVING_SIDE_MOST 4096
#define LIVING_STEPS_MOST 8
#define LIVING_KEPT_FRAMES 120
#define LIVING_KNOBS 32

namespace graphics {

	struct mesh_drawer;

	extern const char* const living_shader_head;

	extern const char* const living_shader_source;

	extern const char* const living_show_source;

	extern const char* const living_board_source;

	struct living_item {

		stock::name name;
		stock::name file;
		float own [ 4 ] = { };
		int32_t width = 256;
		int32_t height = 256;
		float rate = 60.0f;

	};

	struct living_slot {

		living_item asked;
		paint_program program;
		gpu::shader code;
		gpu::pipeline pipeline;
		gpu::texture pictures [ 2 ];
		gpu::bind_set sets [ 2 ];
		double time = 0.0;
		int64_t steps = 0;
		int32_t idle = 0;
		uint32_t shown_from = 0;

	};

	struct living_knobs {

		float own [ 4 ] = { };
		float time = 0.0f;
		float step = 0.0f;
		uint32_t count = 0;
		uint32_t spare = 0;

	};

	static_assert ( sizeof ( living_knobs ) == LIVING_KNOBS );

	struct living_state {

		stock::list < living_slot > slots;
		gpu::shader keep;
		gpu::pipeline keep_pipeline;
		gpu::shader show;
		gpu::pipeline show_pipeline;
		gpu::shader board;
		gpu::pipeline board_pipeline;
		gpu::bind_layout layouts [ 4 ];
		int32_t before_binding = 0;
		int32_t after_binding = 0;
		bool tried = false;

	};

	bool living_live ( stock::name path );

	bool living_read ( void* context, const char* name, const char* from, stock::text& path, stock::text& source );

	bool living_compile ( const stock::text& root, const stock::text& code, paint_program& out );

	bool living_begin ( mesh_drawer& drawer );

	gpu::pipeline living_pipeline ( const mesh_drawer& drawer, gpu::shader code, const char* name );

	void living_fill ( mesh_drawer& drawer, living_slot& into );

	bool living_make ( mesh_drawer& drawer, living_slot& into, gpu::texture seen );

	void living_drop ( mesh_drawer& drawer, living_slot& which );

	void living_forget ( mesh_drawer& drawer, living_slot& which );

	living_slot* living_place ( mesh_drawer& drawer, const living_item& asked );

	void living_take ( mesh_drawer& drawer, const living_item& item, double time );

	int64_t living_due ( const living_slot& of );

	bool living_step ( mesh_drawer& drawer, gpu::commands list, living_slot& at, gpu::pipeline pipeline, int32_t from );

	bool living_run ( mesh_drawer& drawer, gpu::commands list );

	bool living_show ( mesh_drawer& drawer, gpu::commands list, stock::name name, gpu::texture from, int32_t width, int32_t height, bool clear = false );

	gpu::texture living_found ( const mesh_drawer& drawer, const stock::text& path );

	int32_t living_reload ( mesh_drawer& drawer, const stock::text& path );

	void living_end ( mesh_drawer& drawer );

}