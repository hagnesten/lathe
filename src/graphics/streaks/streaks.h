#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/names/names.h"
#include "gpu/device/device.h"
#include "gpu/drawing/drawing.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"
#include "graphics/creases/creases.h"
#include "graphics/instances/instances.h"
#include "graphics/post/post.h"
#include "stock/math/transforms/transforms.h"

#define STREAKS_ROW_BYTES 112
#define STREAKS_THIN 0.01f
#define STREAKS_LONGEST_STEP 0.25
#define STREAKS_TILES_HIGH 40

namespace graphics {

	struct mesh_drawer;

	extern const char* const streaks_boxes_source;

	extern const char* const streaks_shader_source;

	struct streak_mover {

		stock::name file;
		float model [ 16 ] = { };
		float before [ 16 ] = { };
		stock::list < stock::transform > pose;
		stock::list < stock::transform > pose_before;

	};

	struct streak_row {

		float middle [ 4 ] = { };
		float across [ 4 ] = { };
		float up [ 4 ] = { };
		float forward [ 4 ] = { };
		float moved [ 3 ] [ 4 ] = { };

	};

	static_assert ( sizeof ( streak_row ) == STREAKS_ROW_BYTES, "a row is read as seven float4 by the shader" );

	struct streak_drawer {

		gpu::device on;
		gpu::shader vertex;
		gpu::shader pixel;
		gpu::bind_layout layouts [ 4 ];
		gpu::pipeline pipeline;
		instance_memory rows;
		int32_t deep_binding = 0;
		stock::text problem;

	};

	struct streak_picture {

		gpu::texture own;
		gpu::texture whole;
		gpu::texture tiles;
		gpu::texture around;
		gpu::texture light;
		gpu::bind_set set;
		int32_t width = 0;
		int32_t height = 0;
		int32_t blur_width = 0;
		int32_t blur_height = 0;
		int32_t tile = 0;
		uint64_t camera = 0;
		double origin [ 3 ] = { };
		double time = 0.0;
		float view_projection [ 16 ] = { };
		bool known = false;

	};

	struct streak_frame {

		const float* view_projection = nullptr;
		const float* eye = nullptr;
		const double* origin = nullptr;
		uint64_t camera = 0;
		double time = 0.0;

	};

	bool streaks_begin ( streak_drawer& drawer, gpu::device on );

	void streaks_end ( streak_drawer& drawer );

	bool streaks_post_begin ( post_drawer& drawer, const char* source );

	void streaks_post_end ( post_drawer& drawer );

	bool streaks_make ( streak_drawer& drawer, int32_t width, int32_t height, const crease_picture& surfaces, streak_picture& out );

	bool streaks_blur_make ( post_drawer& drawer, int32_t width, int32_t height, streak_picture& out );

	void streaks_blur_drop ( gpu::device on, streak_picture& which );

	void streaks_drop ( gpu::device on, streak_picture& which );

	struct mesh_model_slot;

	bool streaks_row ( const streak_mover& mover, const float* low, const float* high, streak_row& out );

	void streaks_bones ( const streak_mover& mover, const mesh_model_slot& file, stock::list < streak_row >& out );

	bool streaks_boxes ( streak_drawer& drawer, const mesh_drawer& meshes, gpu::commands list, const stock::list < streak_mover >& movers, const float* view_projection, const float* eye, streak_picture& into );

	float streaks_back ( const streak_picture& before, const streak_frame& now, float shutter, float* out );

	bool streaks_draw ( post_drawer& drawer, gpu::commands list, gpu::texture light, const crease_picture& surfaces, const streak_frame& now, const streak_settings& settings, streak_picture& into );

}