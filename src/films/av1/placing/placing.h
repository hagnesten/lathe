#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/av1/guessing/guessing.h"
#include "films/av1/state/state.h"

namespace films {

	int32_t av1_color_tx ( const av1_decoder& of, const av1_tile& tile );

	av1_guess_place av1_guess_at ( const av1_decoder& of, const av1_tile& tile, int32_t plane, int32_t x, int32_t y, int32_t wide_log, int32_t high_log );

	void av1_place_block ( av1_decoder& of, av1_tile& tile );

	void av1_place_leaves ( av1_decoder& of, av1_tile& tile, int32_t& leaf, int32_t x, int32_t y, int32_t wide, int32_t high );

	void av1_place ( av1_decoder& of, av1_tile& tile, int32_t plane, int32_t tx, int32_t x, int32_t y );

	void av1_place_still ( av1_decoder& of, av1_tile& tile, int32_t plane, int32_t tx, int32_t x, int32_t y );

}