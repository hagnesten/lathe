#pragma once

#include "stock/essentials/integers/integers.h"

#define ASTC_VALUES_MOST 64
#define ASTC_WEIGHT_RANGES 12
#define ASTC_COLOR_RANGES 17

namespace image {

	struct astc_range {

		uint8_t bits = 0;
		bool trits = false;
		bool quints = false;

	};

	struct astc_source {

		uint8_t bytes [ 16 ] = { };
		int32_t at = 0;
		int32_t end = 0;

		uint32_t take ( int32_t count );

	};

	extern const astc_range astc_weight_ranges [ ASTC_WEIGHT_RANGES ];

	extern const astc_range astc_color_ranges [ ASTC_COLOR_RANGES ];

	int32_t astc_integers_bits ( const astc_range& range, int32_t count );

	void astc_trits ( uint32_t packed, uint8_t out [ 5 ] );

	void astc_quints ( uint32_t packed, uint8_t out [ 3 ] );

	void astc_integers ( astc_source& from, const astc_range& range, int32_t count, uint8_t* out );

	uint8_t astc_color_widen ( const astc_range& range, uint8_t value );

	uint8_t astc_weight_widen ( const astc_range& range, uint8_t value );

}