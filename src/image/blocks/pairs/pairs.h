#pragma once

#include "stock/essentials/integers/integers.h"
#include "image/blocks/fitting/fitting.h"

#define PAIRS_CLEAR_BELOW 128

namespace image {

	struct color_pair {

		int32_t ends [ 2 ] [ 3 ] = { };
		uint32_t picks = 0;
		float error = 0.0f;

	};

	struct single_pair {

		int32_t ends [ 2 ] = { };
		uint64_t picks = 0;
		int32_t error = 0;

	};

	void pairs_color_table ( const int32_t ends [ 2 ] [ 3 ], bool four, int32_t table [ 4 ] [ 3 ] );

	void pairs_color_pick ( const block_points& points, bool four, color_pair& pair );

	void pairs_color_ends ( const float* from, const float* to, color_pair& pair );

	void pairs_color_climb ( const block_points& points, bool four, color_pair& pair );

	void pairs_color_flat ( const block_points& points, color_pair& pair );

	void pairs_color_encode ( const uint8_t* rgba, bool cut, uint8_t* out );

	void pairs_single_table ( const int32_t* ends, int32_t* table );

	void pairs_single_pick ( const uint8_t* values, int32_t stride, single_pair& pair );

	void pairs_single_encode ( const uint8_t* values, int32_t stride, uint8_t* out );

}