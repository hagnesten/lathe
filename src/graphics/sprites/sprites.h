#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/resources/resources.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/device/device.h"
#include "jobs/pool/pool.h"
#include "graphics/hulls/hulls.h"
#include "graphics/instances/instances.h"
#include "graphics/stencils/stencils.h"

#define SPRITE_DRAW_DATA 80
#define SPRITE_INSTANCE_BYTES 32
#define SPRITE_DRAWN_BYTES 48
#define SPRITE_CORNERS 4
#define SPRITE_CORNERS_CUT 8
#define SPRITE_FILL_GRAIN 16384

namespace graphics {

	extern const char* const sprite_shader_source;

	enum class sprite_sorting : int32_t {

		SUBMISSION,
		ORDER

	};

	struct sprite {

		gpu::texture page;
		float source [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
		float position [ 2 ] = { 0.0f, 0.0f };
		float size [ 2 ] = { 1.0f, 1.0f };
		float pivot [ 2 ] = { 0.5f, 0.5f };
		float angle = 0.0f;
		float tint [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		bool flip_x = false;
		bool flip_y = false;
		int32_t layer = 0;
		float order = 0.0f;
		sprite_hull hull;

	};

	struct sprite_instance {

		float center [ 2 ] = { 0.0f, 0.0f };
		float size [ 2 ] = { 0.0f, 0.0f };
		float angle = 0.0f;
		uint16_t uv_low [ 2 ] = { 0, 0 };
		uint16_t uv_high [ 2 ] = { 0, 0 };
		uint8_t tint [ 4 ] = { 0, 0, 0, 0 };

	};

	struct sprite_page_set {

		gpu::texture page;
		gpu::bind_set set;

	};

	struct sprite_batch {

		int32_t first = 0;
		int32_t count = 0;
		gpu::texture page;
		int32_t width = 1;
		int32_t height = 1;

	};

	struct sprite_drawer {

		gpu::device on;
		gpu::shader vertex;
		gpu::shader pixel;
		gpu::bind_layout layouts [ 4 ];
		gpu::pipeline pipeline;
		stencil_gate gate;
		gpu::sampler filter;
		int32_t page_binding = 0;
		int32_t filter_binding = 0;
		stock::list < sprite_page_set > pages;
		instance_memory instances;
		int64_t offset = 0;
		stock::list < sprite > requests;
		stock::list < int32_t > sorted;
		stock::list < uint64_t > keys;
		stock::list < uint64_t > sort_keys;
		stock::list < uint32_t > page_values;
		stock::list < sprite_batch > batches;
		bool y_down = false;
		sprite_sorting sorting = sprite_sorting::SUBMISSION;
		bool keyed_by_order = false;
		bool cut = false;
		jobs::pool* workers = nullptr;
		int32_t draws = 0;
		stock::text problem;

	};

	bool sprites_begin ( sprite_drawer& drawer, gpu::device on, gpu::format target, bool y_down, bool smooth, bool coverage = false, const gpu::blend_desc* blend = nullptr, const char* source = nullptr, const char* vertex_entry = nullptr, const char* pixel_entry = nullptr );

	void sprites_end ( sprite_drawer& drawer );

	void sprites_add ( sprite_drawer& drawer, const sprite& one );

	void sprites_clear ( sprite_drawer& drawer );

	void sprites_sort ( sprite_drawer& drawer );

	uint64_t sprite_sort_key ( const sprite& one, bool by_order );

	void sprite_ends ( const sprite& one, int32_t page_width, int32_t page_height, bool y_down, uint16_t* uv_low, uint16_t* uv_high );

	void sprite_instance_fill ( const sprite& one, int32_t page_width, int32_t page_height, bool y_down, sprite_instance& into );

	gpu::bind_set sprites_page_set ( sprite_drawer& drawer, gpu::texture page );

	void sprites_forget ( sprite_drawer& drawer, gpu::texture page );

	void sprites_fill_range ( sprite_drawer& drawer, const sprite_batch& batch, int32_t begin, int32_t end, uint8_t* into );

	bool sprites_draw ( sprite_drawer& drawer, gpu::commands list, const float* camera );

	bool sprites_prepare ( sprite_drawer& drawer );

	bool sprites_set ( sprite_drawer& drawer, gpu::commands list, const float* camera, const stencil_cut* cut );

	bool sprites_draw_span ( sprite_drawer& drawer, gpu::commands list, const float* camera, int32_t first, int32_t count, const stencil_cut* cut = nullptr );

	bool sprites_draw_kept ( sprite_drawer& drawer, gpu::commands list, const float* camera, gpu::buffer instances, gpu::texture page, int32_t first, int32_t count, bool cornered, const stencil_cut* cut = nullptr );

	void sprites_camera_pixels ( int32_t width, int32_t height, bool y_down, float* camera );

}