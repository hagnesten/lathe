#pragma once

#include "stock/essentials/integers/integers.h"
#include "image/blocks/fitting/fitting.h"

#define MODES_MOST 8

namespace image {

	enum class effort : int32_t {

		QUICK,
		GOOD,
		BEST

	};

	struct mode_shape {

		int32_t parts = 1;
		int32_t part_bits = 0;
		int32_t turn_bits = 0;
		int32_t swap_bits = 0;
		int32_t color_bits = 0;
		int32_t alpha_bits = 0;
		int32_t lows = 0;
		int32_t pick_bits = 0;
		int32_t second_bits = 0;

	};

	struct mode_block {

		int32_t mode = 0;
		int32_t part = 0;
		int32_t turn = 0;
		int32_t swapped = 0;
		int32_t ends [ 3 ] [ 2 ] [ 4 ] = { };
		int32_t lows [ 3 ] [ 2 ] = { };
		uint8_t picks [ BLOCK_PIXELS ] = { };
		uint8_t seconds [ BLOCK_PIXELS ] = { };
		float error = 0.0f;

	};

	struct mode_source {

		uint8_t rgba [ BLOCK_PIXELS * 4 ] = { };
		bool solid = true;

	};

	extern const mode_shape mode_shapes [ MODES_MOST ];

	int32_t modes_share ( int32_t bits, int32_t pick );

	int32_t modes_value ( const mode_shape& shape, const mode_block& block, int32_t part, int32_t end, int32_t channel );

	float modes_pick ( const block_points& points, const int32_t ends [ 2 ] [ 4 ], int32_t first, int32_t bits, uint8_t* picks );

	int32_t modes_nearest ( float value, int32_t bits, int32_t low );

	void modes_ends ( const mode_shape& shape, const float* from, const float* to, int32_t first, int32_t channels, bool solid, mode_block& block, int32_t part );

	float modes_fit ( const mode_shape& shape, const block_points& points, int32_t first, int32_t bits, bool solid, mode_block& block, int32_t part, uint8_t* picks );

	void modes_try ( const mode_source& source, int32_t mode, int32_t part, int32_t turn, int32_t swapped, mode_block& best );

	void modes_rank ( const mode_source& source, int32_t parts, int32_t choices, int32_t* order, int32_t wanted );

	void modes_write ( mode_block& block, uint8_t* out );

	void modes_encode ( const uint8_t* rgba, effort care, uint8_t* out );

}