#pragma once

#include "stock/essentials/integers/integers.h"
#include "image/blocks/laying/laying.h"
#include "image/blocks/fitting/fitting.h"
#include "image/blocks/modes/modes.h"

#define BRIGHT_MOST 14
#define BRIGHT_TOP 31743

namespace image {

	struct bright_shape {

		int32_t tag = 0;
		int32_t tag_bits = 0;
		int32_t parts = 1;
		int32_t bits = 0;
		int32_t steps [ 3 ] = { };
		const char* fields = "";

	};

	struct bright_block {

		int32_t shape = 0;
		int32_t part = 0;
		int32_t ends [ 2 ] [ 2 ] [ 3 ] = { };
		uint8_t picks [ BLOCK_PIXELS ] = { };
		float error = 0.0f;

	};

	extern const bright_shape bright_shapes [ BRIGHT_MOST ];

	void bright_fields ( const bright_shape& shape, laid_bits& bits, const int32_t ends [ 2 ] [ 2 ] [ 3 ] );

	int32_t bright_widen ( int32_t value, int32_t bits, bool below );

	int32_t bright_finish ( int32_t value, bool below );

	int32_t bright_narrow ( float value, int32_t bits, bool below );

	int32_t bright_level ( uint16_t half, bool below );

	float bright_pick ( const block_points& points, const int32_t ends [ 2 ] [ 3 ], const bright_shape& shape, bool below, uint8_t* picks );

	bool bright_steps_fit ( const bright_shape& shape, const bright_block& block );

	void bright_flip ( const bright_shape& shape, bright_block& block );

	void bright_try ( const float values [ BLOCK_PIXELS ] [ 3 ], int32_t shape, int32_t part, bool below, bright_block& best );

	void bright_encode ( const uint16_t* rgba, bool below, effort care, uint8_t* out );

}