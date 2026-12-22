#pragma once

#include "stock/essentials/integers/integers.h"
#include "image/blocks/fitting/fitting.h"
#include "image/blocks/modes/modes.h"

#define HALVES_WHOLE 0xffffffffu
#define HALVES_WORST 0x7fffffff

namespace image {

	extern const int32_t halves_steps [ 8 ] [ 2 ];
	extern const int32_t halves_gaps [ 8 ];
	extern const int32_t halves_alphas [ 16 ] [ 8 ];

	struct half_fit {

		int32_t color [ 3 ] = { };
		int32_t table = 0;
		uint32_t picks = 0;
		int32_t error = HALVES_WORST;

	};

	struct half_block {

		uint64_t bits = 0;
		int32_t error = HALVES_WORST;

	};

	uint32_t halves_mask ( bool stacked, int32_t half );

	int32_t halves_paint ( const uint8_t* rgba, uint32_t mask, const int32_t paint [ 4 ] [ 3 ], uint32_t& picks );

	void halves_middle ( const uint8_t* rgba, uint32_t mask, float* out );

	void halves_try ( const uint8_t* rgba, uint32_t mask, int32_t most, const int32_t* color, half_fit& best );

	void halves_find ( const uint8_t* rgba, uint32_t mask, int32_t most, effort care, const int32_t* low, const int32_t* high, half_fit& best );

	void halves_split ( const uint8_t* rgba, bool stacked, bool close, effort care, half_block& best );

	uint64_t halves_spill ( int32_t high, int32_t low, int32_t at );

	void halves_tones ( const int32_t colors [ 2 ] [ 3 ], bool even, int32_t gap, int32_t paint [ 4 ] [ 3 ] );

	void halves_two_tones ( const uint8_t* rgba, half_block& best );

	uint64_t halves_tones_bits ( const int32_t colors [ 2 ] [ 3 ], bool even, int32_t gap );

	int32_t halves_slope_error ( const uint8_t* rgba, const int32_t corners [ 3 ] [ 3 ] );

	void halves_slope_color ( const int32_t corners [ 3 ] [ 3 ], int32_t x, int32_t y, int32_t* out );

	void halves_slope ( const uint8_t* rgba, effort care, half_block& best );

	void halves_color_encode ( const uint8_t* rgba, effort care, uint8_t* out );

	int32_t halves_alpha_error ( const uint8_t* values, int32_t stride, int32_t middle, int32_t scale, int32_t table, uint64_t& picks );

	void halves_alpha_encode ( const uint8_t* values, int32_t stride, uint8_t* out );

}