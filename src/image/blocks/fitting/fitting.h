#pragma once

#include "stock/essentials/integers/integers.h"

#define BLOCK_PIXELS 16

namespace image {

	struct block_points {

		float values [ BLOCK_PIXELS ] [ 4 ] = { };
		int32_t places [ BLOCK_PIXELS ] = { };
		int32_t count = 0;
		int32_t channels = 4;

	};

	void fitting_line ( const block_points& points, float* from, float* to );

	bool fitting_solve ( const block_points& points, const float* shares, float* from, float* to );

	float fitting_spread ( const block_points& points );

}