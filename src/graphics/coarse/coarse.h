#pragma once

#include "stock/essentials/integers/integers.h"

namespace graphics {

	struct coarse_layer {

		int32_t first = 0;
		int32_t count = 0;
		int32_t page = -1;
		float corner [ 2 ] = { };
		float step = 1.0f;
		int32_t across = 0;
		int32_t down = 0;

	};

	void coarse_camera ( const coarse_layer& layer, int32_t width, int32_t height, const float* camera, float* out );

	void coarse_clip ( const coarse_layer& layer, const int32_t* clip, int32_t* out );

}