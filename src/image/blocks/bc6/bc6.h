#pragma once

#include "stock/essentials/integers/integers.h"

#define BC6_MODES 14
#define BC6_END_BITS_MOST 75

namespace image {

	struct bc6_mode {

		uint8_t code = 0;
		uint8_t code_bits = 0;
		bool two = false;
		bool moved = false;
		uint8_t base_bits = 0;
		uint8_t move_bits [ 3 ] = { };
		const char* order = nullptr;

	};

	struct bc6_place {

		uint8_t end = 0;
		uint8_t channel = 0;
		uint8_t bit = 0;

	};

	struct bc6_layout {

		bc6_mode mode;
		bc6_place places [ BC6_END_BITS_MOST ];
		int32_t count = 0;

	};

	struct bc6_layouts {

		bc6_layout modes [ BC6_MODES ];

		bc6_layouts ( );

	};

	void bc6_places ( bc6_layout& into );

	int32_t bc6_extend ( int32_t value, int32_t bits );

	int32_t bc6_widen ( int32_t value, int32_t bits, bool negatives );

	uint16_t bc6_half ( int32_t value, bool negatives );

	void bc6_block ( const uint8_t* block, const bc6_layouts& layouts, bool negatives, uint16_t* rgba );

}