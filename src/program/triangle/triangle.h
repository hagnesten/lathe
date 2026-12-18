#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define TRIANGLE_DRAW_DATA 96

namespace program {

	struct triangle_corners {

		float positions [ 3 ] [ 4 ] = { };
		float colors [ 3 ] [ 4 ] = { };

	};

	void triangle_vertex_words ( stock::list < uint32_t >& out );

	void triangle_pixel_words ( stock::list < uint32_t >& out );

	triangle_corners triangle_turned ( double angle );

	int32_t triangle_run ( int32_t frame_limit );

	int32_t triangle_save_shaders ( const char* folder );

}