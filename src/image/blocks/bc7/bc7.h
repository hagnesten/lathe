#pragma once

#include "stock/essentials/integers/integers.h"

#define BC7_MODES 8
#define BC7_SHAPES 64

namespace image {

	struct bc7_mode {

		uint8_t subsets;
		uint8_t shape_bits;
		uint8_t swap_bits;
		uint8_t choice_bits;
		uint8_t color_bits;
		uint8_t alpha_bits;
		uint8_t own_low_bits;
		uint8_t shared_low_bits;
		uint8_t pick_bits;
		uint8_t second_bits;

	};

	int32_t bc7_subset ( int32_t subsets, int32_t shape, int32_t texel );

	int32_t bc7_anchor ( int32_t subsets, int32_t shape, int32_t subset );

	int32_t bc7_weight ( int32_t bits, uint32_t pick );

	void bc7_block ( const uint8_t* block, uint16_t* rgba );

}