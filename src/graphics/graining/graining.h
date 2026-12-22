#pragma once

#include "stock/essentials/integers/integers.h"
#include "graphics/post/post.h"

#define GRAINING_STEADY 24.0
#define GRAINING_TURNS 65536
#define GRAINING_DEEPEST 0.08f

namespace graphics {

	extern const char* const graining_shader_source;

	void graining_knobs ( const post_settings& settings, int32_t height, double time, float* out );

}