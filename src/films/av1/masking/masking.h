#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/av1/state/state.h"

#define AV1_WEDGE_SIDE 64
#define AV1_MASK_WHOLE 64

namespace films {

	int32_t av1_wedge_slanted ( int32_t row, int32_t col );

	int32_t av1_wedge_at ( int32_t way, int32_t row, int32_t col );

	void av1_mask_wedge ( av1_tile& tile );

	void av1_mask_apart ( av1_tile& tile, int32_t wide, int32_t high, int32_t depth );

	void av1_mask_still ( av1_tile& tile, int32_t wide, int32_t high );

	int32_t av1_mask_read ( const uint8_t* mask, int32_t x, int32_t y, int32_t across, int32_t down );

}