#pragma once

#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/device/device.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"

#define HAZES_MISTS_MOST 64
#define HAZES_STEPS_MOST 128
#define HAZES_HEAD_ROWS 1
#define HAZES_MIST_ROWS 6

namespace graphics {

	struct mesh_drawer;

	struct scene_view;

	extern const char* const hazes_source;

	struct mist_item {

		float inward [ 12 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f };
		float half [ 3 ] = { 1.0f, 1.0f, 1.0f };
		bool ball = false;
		float soft = 0.5f;
		float color [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float density = 0.0f;
		float uneven = 0.0f;
		float puffs = 2.0f;
		float drifted = 0.0f;

	};

	struct haze_scene {

		bool on = false;
		float sun = 1.0f;
		float lamps = 1.0f;
		float forward = 0.4f;
		float reach = 80.0f;
		int32_t steps = 32;
		stock::list < mist_item > mists;

	};

	struct haze_drawer {

		gpu::device on;
		gpu::shader vertex;
		gpu::shader march;
		gpu::shader lay;
		gpu::pipeline march_pipeline;
		gpu::pipeline lay_pipeline;
		stock::text problem;

	};

	struct haze_picture {

		gpu::texture light;
		int32_t width = 0;
		int32_t height = 0;

	};

	bool hazes_begin ( haze_drawer& drawer, const mesh_drawer& meshes, gpu::format light );

	void hazes_end ( haze_drawer& drawer );

	bool hazes_make ( gpu::device on, int32_t width, int32_t height, haze_picture& out );

	void hazes_drop ( gpu::device on, haze_picture& which );

	bool hazes_wanted ( const scene_view& view );

	int64_t hazes_bytes ( const haze_scene& scene );

	void hazes_write ( const haze_scene& scene, float* into );

	bool hazes_draw ( haze_drawer& drawer, mesh_drawer& meshes, gpu::commands list, const scene_view& view, const float* view_projection, gpu::texture light, int32_t width, int32_t height, haze_picture& into );

	bool hazes_pass ( haze_drawer& drawer, gpu::commands list, gpu::pipeline by, gpu::bind_set lit, const float* constants, gpu::texture into, int32_t width, int32_t height, const char* name );

}