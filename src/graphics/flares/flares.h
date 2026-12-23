#pragma once

#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/device/device.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"
#include "graphics/creases/creases.h"
#include "graphics/post/post.h"

#define FLARES_MOST 32
#define FLARES_GHOSTS 8
#define FLARES_COPY 0
#define FLARES_GLOW 1
#define FLARES_STREAK 2
#define FLARES_GHOST 3
#define FLARES_HALO 4
#define FLARES_SCREEN 5

namespace graphics {

	extern const char* const flares_shader_source;

	struct flare_item {

		float position [ 3 ] = { };
		bool sun = false;
		float color [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float size = 1.0f;
		int32_t ghosts = 5;
		float spread = 1.0f;
		float halo = 0.0f;
		float streak = 0.0f;
		float turn = 0.0f;
		float fringe = 0.0f;
		float near = 0.0f;

	};

	struct flare_screen {

		bool on = false;
		float color [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float threshold = 1.0f;
		int32_t ghosts = 5;
		float spread = 1.0f;
		float halo = 0.0f;
		float fringe = 0.0f;

	};

	struct flare_ghost {

		float along = 0.0f;
		float size = 0.0f;
		float color [ 3 ] = { };

	};

	extern const flare_ghost flares_ghosts [ FLARES_GHOSTS ];

	struct flare_drawer {

		gpu::device on;
		gpu::shader vertex;
		gpu::shader pixel;
		gpu::pipeline copy;
		gpu::pipeline add;
		stock::text problem;

	};

	struct flare_picture {

		gpu::texture light;
		post_chain chain;

	};

	struct flare_run {

		const stock::list < flare_item >* items = nullptr;
		flare_screen screen;
		const crease_picture* surfaces = nullptr;
		const float* view_projection = nullptr;
		const float* eye = nullptr;
		int32_t width = 0;
		int32_t height = 0;

	};

	bool flares_begin ( flare_drawer& drawer, const post_drawer& post );

	void flares_end ( flare_drawer& drawer );

	bool flares_make ( gpu::device on, int32_t width, int32_t height, flare_picture& out );

	void flares_drop ( post_drawer& post, flare_picture& which );

	bool flares_place ( const flare_run& run, const flare_item& one, float* at, float& away );

	bool flares_draw ( flare_drawer& drawer, post_drawer& post, gpu::commands list, const flare_run& run, gpu::texture light, flare_picture& into );

	bool flares_item ( flare_drawer& drawer, gpu::commands list, const flare_run& run, const flare_item& one, float* knobs );

	bool flares_part ( gpu::commands list, float* knobs, float across, float down, float wide, float high, int32_t kind, const float* color, float strength );

}