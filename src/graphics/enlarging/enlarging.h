#pragma once

#include "stock/essentials/integers/integers.h"
#include "graphics/post/post.h"

namespace graphics {

	extern const char* const enlarging_shader_source;

	bool enlarging_begin ( post_drawer& drawer, const char* source, gpu::format picture );

	void enlarging_end ( post_drawer& drawer );

	bool enlarging_draw ( post_drawer& drawer, gpu::commands list, gpu::texture from, gpu::texture into, float sharp );

}