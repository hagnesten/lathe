#pragma once
#include "stock/essentials/integers/integers.h"

#define VP9_EDGE_MOST 32

namespace films {

	struct vp9_edge {

		uint16_t* at = nullptr;
		int64_t stride = 0;
		int32_t log = 2;
		int32_t depth = 8;
		bool above = false;
		bool left = false;
		bool beyond = false;
		int32_t across = 0;
		int32_t down = 0;

	};

	uint16_t vp9_mean ( int32_t a, int32_t b );

	uint16_t vp9_mean ( int32_t a, int32_t b, int32_t c );

	void vp9_edge_fill ( const vp9_edge& by, int32_t value );

	void vp9_edge_guess ( const vp9_edge& by, int32_t mode );

	void vp9_edge_slant ( const vp9_edge& by, int32_t mode, const uint16_t* above, const uint16_t* left );

}