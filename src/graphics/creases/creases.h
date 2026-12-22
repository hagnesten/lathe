#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/device/device.h"
#include "gpu/drawing/drawing.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"
#include "graphics/post/post.h"

namespace graphics {

	extern const char* const creases_shader_source;

	struct crease_lens {

		float right [ 4 ] = { };
		float up [ 4 ] = { };
		float ahead [ 4 ] = { };
		float deep_by [ 4 ] = { };
		float middle [ 2 ] = { };
		float reach = 0.0f;
		float strength = 0.0f;
		float size [ 4 ] = { };

	};

	struct crease_drawer {

		gpu::device on;
		gpu::shader vertex;
		gpu::shader trace;
		gpu::shader smooth;
		gpu::bind_layout layouts [ 4 ];
		gpu::pipeline trace_pipeline;
		gpu::pipeline smooth_pipeline;
		int32_t deep_binding = 0;
		int32_t facing_binding = 0;
		int32_t rough_binding = 0;
		stock::text problem;

	};

	struct crease_picture {

		gpu::texture facing;
		gpu::texture deep;
		gpu::texture rough;
		gpu::texture open;
		gpu::bind_set trace_set;
		gpu::bind_set smooth_set;
		int32_t width = 0;
		int32_t height = 0;
		bool traced = false;

	};

	bool creases_begin ( crease_drawer& drawer, gpu::device on );

	void creases_end ( crease_drawer& drawer );

	bool creases_make ( crease_drawer& drawer, int32_t width, int32_t height, crease_picture& out );

	void creases_drop ( crease_drawer& drawer, crease_picture& which );

	void creases_lens ( const float* view_projection, const float* eye, crease_lens& out );

	void creases_head ( const crease_picture& of, const float* view_projection, const float* eye, float sun_contact, float* out );

	bool creases_surface ( gpu::commands list, crease_drawer& drawer, const crease_picture& into );

	bool creases_pass ( gpu::commands list, crease_drawer& drawer, const crease_picture& of, const crease_lens& lens, bool smoothing );

	bool creases_draw ( gpu::commands list, crease_drawer& drawer, crease_picture& of, const float* view_projection, const float* eye, const crease_settings& settings );

}