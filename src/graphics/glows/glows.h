#pragma once

#include "stock/essentials/integers/integers.h"
#include "gpu/device/device.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"
#include "graphics/post/post.h"

#define GLOWS_GATHER 0
#define GLOWS_TURN 1
#define GLOWS_SHAPE 2
#define GLOWS_JOIN 3
#define GLOWS_LAY 4
#define GLOWS_RADIX 8
#define GLOWS_SIDE 512
#define GLOWS_SIDE_SMALL 64
#define GLOWS_SMALL_MOST 64

namespace graphics {

	extern const char* const glows_shader_source;

	struct glow_plan {

		uint32_t shape = 0;
		int32_t side = 0;
		float texel = 1.0f;
		float across = 1.0f;

	};

	struct glow_picture {

		glow_plan made;
		gpu::texture turned [ 2 ];
		gpu::texture shape;

	};

	bool glows_begin ( post_drawer& drawer, const char* source );

	void glows_end ( post_drawer& drawer );

	void glows_drop ( post_drawer& drawer, glow_picture& which );

	glow_plan glows_plan ( gpu::texture shape, int32_t width, int32_t height, float size );

	bool glows_make ( post_drawer& drawer, int32_t side, glow_picture& out );

	bool glows_turn ( post_drawer& drawer, gpu::commands list, glow_picture& work, bool back );

	bool glows_draw ( post_drawer& drawer, gpu::commands list, const post_light& from, gpu::texture shape, int32_t width, int32_t height, const post_settings& settings, post_chain& chain, glow_picture& work );

}