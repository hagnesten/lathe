#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/resources/resources.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/device/device.h"
#include "graphics/instances/instances.h"
#include "graphics/lighting/lighting.h"

#define FLOODING_PICTURES 4
#define FLOODING_PIPELINES 8
#define FLOODING_KNOBS 16
#define FLOODING_KNOB_BYTES 64
#define FLOODING_QUAD_ROWS 5
#define FLOODING_QUAD_BYTES 80
#define FLOODING_LAYERS 2
#define FLOODING_SIDE_MOST 2048
#define FLOODING_LEVELS_MOST 8
#define FLOODING_SETS_MOST 64
#define FLOODING_IDLE 120

namespace graphics {

	extern const char* const flooding_source;

	enum class flood_step : int32_t {

		OWN,
		GLOWS,
		MATTER,
		SEED,
		JUMP,
		RAYS,
		BOUNCE,
		LIGHT

	};

	struct flood_quad {

		float rows [ FLOODING_QUAD_ROWS ] [ 4 ] = { };

	};

	struct flood_span {

		gpu::texture picture;
		int32_t first = 0;
		int32_t count = 0;

	};

	struct flood_set {

		uint32_t pictures [ FLOODING_PICTURES ] = { };
		gpu::bind_set set;

	};

	struct flood_sheet {

		int32_t full_width = 0;
		int32_t full_height = 0;
		int32_t scale = 0;
		int32_t width = 0;
		int32_t height = 0;
		int32_t levels = 0;
		int32_t wide = 0;
		int32_t high = 0;
		gpu::texture own;
		gpu::texture layers [ FLOODING_LAYERS ];
		gpu::texture matter;
		gpu::texture seeds [ 2 ];
		gpu::texture rays [ 2 ];
		int64_t used = 0;
		bool taken = false;

	};

	struct flood_drawer {

		gpu::device on;
		gpu::shader quad_vertex;
		gpu::shader cover_vertex;
		gpu::shader pixels [ FLOODING_PIPELINES ];
		gpu::pipeline pipelines [ FLOODING_PIPELINES ];
		gpu::bind_layout layouts [ 4 ];
		gpu::sampler filter;
		int32_t slots [ FLOODING_PICTURES + 1 ] = { };
		instance_memory instances;
		int64_t offset = 0;
		stock::list < flood_set > sets;
		stock::list < flood_quad > placed;
		stock::list < flood_span > spans;
		stock::list < flood_sheet > sheets;
		stock::text problem;

	};

	bool flooding_begin ( flood_drawer& drawer, gpu::device on );

	void flooding_end ( flood_drawer& drawer );

	void flooding_clear ( flood_drawer& drawer );

	void flooding_add ( flood_drawer& drawer, const flat_glow& glow, gpu::texture picture, int32_t first );

	bool flooding_prepare ( flood_drawer& drawer );

	int32_t flooding_levels ( int32_t width, int32_t height );

	gpu::texture flooding_texture ( gpu::device on, int32_t width, int32_t height );

	flood_sheet* flooding_sheet ( flood_drawer& drawer, int32_t width, int32_t height, int32_t scale, int64_t frame );

	bool flooding_sheet_fill ( flood_drawer& drawer, flood_sheet& sheet );

	void flooding_sheet_drop ( flood_drawer& drawer, flood_sheet& sheet );

	void flooding_settle ( flood_drawer& drawer, int64_t frame );

	void flooding_forget ( flood_drawer& drawer );

	gpu::bind_set flooding_set ( flood_drawer& drawer, const gpu::texture* pictures );

	bool flooding_pass ( flood_drawer& drawer, gpu::commands list, flood_step step, gpu::texture into, int32_t width, int32_t height, const gpu::texture* pictures, const float* knobs );

	bool flooding_quads ( flood_drawer& drawer, gpu::commands list, const flood_sheet& sheet, flood_step step, int32_t first, int32_t count );

	bool flooding_matter ( flood_drawer& drawer, gpu::commands list, flood_sheet& sheet, gpu::texture light, gpu::texture surface );

	bool flooding_rays ( flood_drawer& drawer, gpu::commands list, flood_sheet& sheet, const float* sky );

	bool flooding_spread ( flood_drawer& drawer, gpu::commands list, flood_sheet& sheet, const flat_flood& flood, gpu::texture light, gpu::texture surface );

	bool flooding_render ( flood_drawer& drawer, gpu::commands list, const flat_flood& flood, gpu::texture light, gpu::texture surface, int32_t width, int32_t height, int32_t first, int32_t count, int64_t frame );

}