#pragma once

#include "stock/essentials/integers/integers.h"
#include "gpu/device/device.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"
#include "graphics/creases/creases.h"
#include "graphics/post/post.h"

#define FOCUSING_TILES_HIGH 40
#define FOCUSING_FILM_HIGH 0.024f

namespace graphics {

	extern const char* const focusing_shader_source;

	struct focus_picture {

		gpu::texture halves;
		gpu::texture reach;
		gpu::texture around;
		gpu::texture behind;
		gpu::texture before;
		gpu::texture light;
		int32_t width = 0;
		int32_t height = 0;
		int32_t tile = 0;

	};

	bool focusing_begin ( post_drawer& drawer, const char* source );

	void focusing_end ( post_drawer& drawer );

	float focusing_scale ( float field_y, float aperture, float distance );

	bool focusing_make ( post_drawer& drawer, int32_t width, int32_t height, focus_picture& out );

	void focusing_drop ( post_drawer& drawer, focus_picture& which );

	bool focusing_draw ( post_drawer& drawer, gpu::commands list, gpu::texture light, const crease_picture& surfaces, const float* view_projection, const float* eye, const focus_settings& settings, focus_picture& into );

}