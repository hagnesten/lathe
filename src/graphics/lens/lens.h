#pragma once

#include "graphics/post/post.h"

namespace graphics {

	extern const char* const lens_shader_source;

	bool lens_plain ( const lens_settings& settings );

	void lens_knobs ( const lens_settings& settings, float aspect, float* out );

}