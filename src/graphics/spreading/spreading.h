#pragma once

#include "stock/essentials/integers/integers.h"
#include "gpu/drawing/drawing.h"
#include "gpu/resources/resources.h"

#define SPREADING_ACROSS 0
#define SPREADING_DOWN 1

namespace graphics {

	struct post_drawer;

	struct mesh_drawer;

	struct scene_view;

	struct spread_picture {

		gpu::texture light;
		gpu::texture deep;
		gpu::texture across;
		gpu::texture change;
		int32_t width = 0;
		int32_t height = 0;

	};

	extern const char* const spreading_shader_source;

	bool spreading_begin ( post_drawer& drawer, const char* source );

	void spreading_end ( post_drawer& drawer );

	bool spreading_wanted ( const mesh_drawer& meshes, const scene_view& view );

	bool spreading_make ( gpu::device on, int32_t width, int32_t height, spread_picture& out );

	void spreading_drop ( gpu::device on, spread_picture& which );

	bool spreading_surface ( gpu::commands list, gpu::device on, const spread_picture& into );

	bool spreading_draw ( post_drawer& drawer, gpu::commands list, const spread_picture& of, const float* view_projection, const float* eye );

}