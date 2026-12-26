#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/device/device.h"
#include "gpu/frames/frames.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"
#include "graphics/sampling/sampling.h"

#define CLOUDS_ROWS 6
#define CLOUDS_STEPS_MOST 256
#define CLOUDS_TILE 4.0f
#define CLOUDS_TURNS 8.0
#define CLOUDS_LAY_DATA 16
#define CLOUDS_SHADE_SIZE 512
#define CLOUDS_SHADE_CLOUDS 12.0f
#define CLOUDS_SHADE_LOW 0.05f

namespace graphics {

	struct mesh_drawer;

	struct mesh_light;

	struct scene_view;

	extern const char* const clouds_source;

	extern const char* const clouds_lay_source;

	struct cloud_layer {

		bool on = false;
		float color [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float cover = 0.5f;
		float uneven = 0.5f;
		float density = 0.03f;
		float ragged = 0.5f;
		float low = 1500.0f;
		float thick = 1000.0f;
		float size = 2000.0f;
		float reach = 80000.0f;
		float sea = 0.0f;
		float place [ 2 ] = { 0.0f, 0.0f };
		float shadow = 1.0f;
		int32_t steps = 64;
		bool over = true;
		bool mirrored = true;

	};

	struct cloud_shadow {

		float low = 0.0f;
		float thick = 1.0f;
		float wide = 1.0f;
		float strength = 0.0f;
		float middle [ 2 ] = { 0.0f, 0.0f };
		float lean [ 2 ] = { 0.0f, 0.0f };

	};

	struct cloud_drawer {

		gpu::device on;
		gpu::shader vertex;
		gpu::shader march;
		gpu::shader shade;
		gpu::shader round;
		gpu::shader lay_vertex;
		gpu::shader lay;
		gpu::bind_layout march_layouts [ 4 ];
		gpu::bind_layout lay_layouts [ 4 ];
		gpu::pipeline march_pipeline;
		gpu::pipeline shade_pipeline;
		gpu::pipeline round_pipeline;
		sampled_pipeline lay_pipeline;
		gpu::texture puffs;
		gpu::texture shaded;
		gpu::sampler filter;
		gpu::bind_set shapes;
		int32_t seen_binding = 0;
		bool filled = false;
		stock::text problem;

	};

	struct cloud_picture {

		gpu::texture behind;
		gpu::texture before;
		gpu::bind_set seen;
		int32_t width = 0;
		int32_t height = 0;

	};

	bool clouds_begin ( cloud_drawer& drawer, const mesh_drawer& meshes );

	void clouds_end ( cloud_drawer& drawer );

	bool clouds_make ( cloud_drawer& drawer, int32_t width, int32_t height, cloud_picture& out );

	void clouds_drop ( gpu::device on, cloud_picture& which );

	bool clouds_wanted ( const scene_view& view );

	bool clouds_shade ( const cloud_layer& layer, const mesh_light& light, cloud_shadow& out );

	void clouds_write ( const cloud_layer& layer, const cloud_shadow& shadow, int32_t width, int32_t height, float* into );

	bool clouds_pass ( cloud_drawer& drawer, gpu::commands list, const gpu::view* into, int32_t count, int32_t width, int32_t height, gpu::pipeline by, gpu::bind_set lit, const float* constants, const char* name );

	bool clouds_fill ( cloud_drawer& drawer, gpu::commands list );

	gpu::bind_set clouds_lit ( mesh_drawer& meshes, const scene_view& view, const cloud_shadow& shadow, const float* view_projection, int32_t width, int32_t height, float* constants );

	bool clouds_round ( cloud_drawer& drawer, mesh_drawer& meshes, gpu::commands list, const scene_view& view, gpu::view into, int32_t width );

	bool clouds_draw ( cloud_drawer& drawer, mesh_drawer& meshes, gpu::commands list, const scene_view& view, const float* view_projection, int32_t width, int32_t height, cloud_picture& into );

	bool clouds_draw_sky ( cloud_drawer& drawer, gpu::commands list, const cloud_picture& from, int32_t samples );

}