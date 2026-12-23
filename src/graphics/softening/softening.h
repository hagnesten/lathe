#pragma once

#include "gpu/device/device.h"
#include "gpu/resources/resources.h"

#define SOFTENING_GATHER 0
#define SOFTENING_DOWN 1
#define SOFTENING_UP 2
#define SOFTENING_LAY 3

namespace graphics {

	struct post_drawer;

	struct post_chain;

	struct mesh_light;

	struct crease_picture;

	extern const char* const softening_shader_source;

	bool softening_begin ( post_drawer& drawer, const char* source );

	void softening_end ( post_drawer& drawer );

	void softening_knobs ( const mesh_light& light, const float* view_projection, const float* eye, const crease_picture& surfaces, float* out );

	bool softening_draw ( post_drawer& drawer, gpu::commands list, const mesh_light& light, const float* view_projection, const float* eye, const crease_picture& surfaces, gpu::texture picture, int32_t width, int32_t height, post_chain& chain );

}