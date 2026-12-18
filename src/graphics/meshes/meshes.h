#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/resources/resources.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/device/device.h"
#include "graphics/instances/instances.h"
#include "graphics/solids/solids.h"

#define MESH_INSTANCE_BYTES 80
#define MESH_DRAW_DATA 128
#define MESH_LINE_BYTES 28

namespace graphics {

	extern const char* const mesh_shader_source;

	extern const char* const mesh_line_source;

	struct mesh_line {

		float from [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float to [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };

	};

	struct mesh_item {

		solid shape = solid::CUBE;
		float model [ 16 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f };
		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };

	};

	struct mesh_light {

		float sun [ 3 ] = { -0.35f, -1.0f, -0.55f };
		float sun_color [ 3 ] = { 1.0f, 0.97f, 0.92f };
		float ambient [ 3 ] = { 0.22f, 0.24f, 0.28f };

	};

	struct mesh_drawer {

		gpu::device on;
		gpu::shader vertex;
		gpu::shader pixel;
		gpu::bind_layout layouts [ 4 ];
		gpu::pipeline pipeline;
		gpu::shader line_vertex;
		gpu::shader line_pixel;
		gpu::bind_layout line_layouts [ 4 ];
		gpu::pipeline lines;
		gpu::buffer points;
		gpu::buffer indices;
		bool filled = false;
		solid_set solids;
		instance_memory instances;
		int32_t draws = 0;
		stock::text problem;

	};

	bool meshes_begin ( mesh_drawer& drawer, gpu::device on, gpu::format color, gpu::format depth );

	void meshes_end ( mesh_drawer& drawer );

	bool meshes_fill ( mesh_drawer& drawer, gpu::commands list );

	bool meshes_draw ( mesh_drawer& drawer, gpu::commands list, const float* view_projection, const float* eye, const mesh_light& light, const mesh_item* items, int32_t count );

	bool meshes_lines_begin ( mesh_drawer& drawer, gpu::device on, gpu::format color, gpu::format depth );

	bool meshes_draw_lines ( mesh_drawer& drawer, gpu::commands list, const float* view_projection, const mesh_line* lines, int32_t count );

}