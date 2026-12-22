#pragma once

#include "stock/essentials/integers/integers.h"
#include "image/blocks/astc/integers/integers.h"

#define ASTC_COLOR_VALUES_MOST 18

namespace image {

	enum class astc_finish : int32_t {

		LINEAR,
		SCREEN,
		HALVES

	};

	struct astc_grid {

		int32_t width = 0;
		int32_t height = 0;
		int32_t planes = 1;
		astc_range range;

	};

	bool astc_grid_read ( uint32_t code, astc_grid& out );

	uint32_t astc_hash ( uint32_t value );

	int32_t astc_part ( int32_t shape, int32_t x, int32_t y, int32_t parts, bool small );

	int32_t astc_infill ( const uint8_t* weights, const astc_grid& grid, int32_t plane, int32_t x, int32_t y, int32_t width, int32_t height );

	uint16_t astc_half ( int32_t value );

	uint16_t astc_mix ( int32_t a, int32_t b, int32_t weight, int32_t channel, bool wide, astc_finish finish );

	bool astc_one_color ( const uint8_t* block, int32_t texels, astc_finish finish, uint16_t* rgba );

	bool astc_read ( const uint8_t* block, int32_t width, int32_t height, astc_finish finish, uint16_t* rgba );

	void astc_magenta ( uint16_t* rgba, int32_t texels, astc_finish finish );

	void astc_block ( const uint8_t* block, int32_t width, int32_t height, astc_finish finish, uint16_t* rgba );

}