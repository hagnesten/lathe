#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/av1/state/state.h"

#define AV1_WARP_HALF 8192
#define AV1_WARP_REACH 8388608
#define AV1_QUOTIENT_PLACES 14
#define AV1_QUOTIENT_BITS 8
#define AV1_SAMPLE_REACH 256

namespace films {

	struct av1_slant {

		int32_t across_x = 0;
		int32_t across_y = 0;
		int32_t down_x = 0;
		int32_t down_y = 0;

	};

	int64_t av1_round_even ( int64_t value, int32_t shift );

	int32_t av1_scale_product ( int64_t value, int32_t factor, int32_t shift );

	int32_t av1_quotient ( int64_t by, int32_t& shift );

	bool av1_slant_of ( const av1_warp& warp, av1_slant& out );

	int32_t av1_sample_product ( int32_t a, int32_t b );

	bool av1_warp_fit ( av1_tile& tile );

}