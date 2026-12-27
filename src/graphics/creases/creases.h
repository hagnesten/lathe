#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/device/device.h"
#include "gpu/drawing/drawing.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"
#include "graphics/mirrors/mirrors.h"
#include "graphics/post/post.h"

namespace graphics {

	extern const char* const creases_shader_source;

	struct crease_lens {

		float right [ 4 ] = { };
		float up [ 4 ] = { };
		float ahead [ 4 ] = { };
		float deep_by [ 4 ] = { };
		float middle [ 4 ] = { };
		float size [ 4 ] = { };

	};

	struct crease_knobs {

		float right [ 4 ] = { };
		float up [ 4 ] = { };
		float deep_by [ 4 ] = { };
		float view [ 4 ] = { };
		float size [ 4 ] = { };
		float before [ 3 ] [ 4 ] = { };

	};

	struct crease_drawer {

		gpu::device on;
		gpu::shader vertex;
		gpu::shader trace [ 2 ];
		gpu::shader smooth;
		gpu::shader spread;
		gpu::bind_layout layouts [ 4 ];
		gpu::pipeline trace_pipelines [ 2 ];
		gpu::pipeline smooth_pipelines [ 2 ];
		gpu::pipeline spread_pipeline;
		gpu::sampler filter;
		int32_t deep_binding = 0;
		int32_t facing_binding = 0;
		int32_t rough_binding = 0;
		int32_t before_binding = 0;
		int32_t filter_binding = 0;
		stock::text problem;

	};

	struct crease_picture {

		gpu::texture facing;
		gpu::texture deep;
		gpu::texture rough;
		gpu::texture even;
		gpu::texture open;
		gpu::bind_set trace_set;
		gpu::bind_set smooth_set;
		gpu::bind_set spread_set;
		int32_t width = 0;
		int32_t height = 0;
		gpu::texture before;
		gpu::texture rayed;
		gpu::texture bound;
		bool lit = false;
		bool traced = false;

	};

	bool creases_begin ( crease_drawer& drawer, gpu::device on );

	void creases_end ( crease_drawer& drawer );

	bool creases_make ( crease_drawer& drawer, int32_t width, int32_t height, bool lit, crease_picture& out );

	bool creases_sets ( crease_drawer& drawer, gpu::texture before, crease_picture& of );

	void creases_drop ( crease_drawer& drawer, crease_picture& which );

	void creases_lens ( const float* view_projection, const float* eye, crease_lens& out );

	void creases_head ( const crease_picture& of, const float* view_projection, const float* eye, float sun_contact, float* out );

	bool creases_surface ( gpu::commands list, crease_drawer& drawer, const crease_picture& into, gpu::texture gloss );

	bool creases_pass ( gpu::commands list, crease_drawer& drawer, const crease_picture& of, const crease_knobs& knobs, gpu::texture into, gpu::pipeline with, gpu::bind_set from, const char* name );

	void creases_before ( const mirror_picture& before, const double* origin, const float* eye, const crease_lens& lens, crease_knobs& out );

	bool creases_draw ( gpu::commands list, crease_drawer& drawer, crease_picture& of, const float* view_projection, const float* eye, const crease_settings& settings, const mirror_picture* before, const double* origin );

}