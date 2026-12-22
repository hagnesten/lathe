#pragma once

#include "stock/essentials/integers/integers.h"
#include "sound/sources/clip/clip.h"

#define PACKED_IMA_STEPS 89
#define PACKED_APPLE_BYTES 34
#define PACKED_APPLE_FRAMES 64
#define PACKED_PAIRS_MOST 256
#define PACKED_SPREAD_LEAST 16
#define PACKED_SPREAD_MOST 16777216

namespace sound {

	struct packed_ima {

		int32_t value = 0;
		int32_t step = 0;

	};

	struct packed_microsoft {

		int32_t first = 0;
		int32_t second = 0;
		int32_t spread = 0;
		int32_t weights [ 2 ] = { };

	};

	float packed_a_law ( uint8_t from );

	float packed_mu_law ( uint8_t from );

	float packed_ima_next ( packed_ima& state, uint32_t nibble );

	float packed_microsoft_next ( packed_microsoft& state, uint32_t nibble );

	int64_t packed_ima_frames ( int32_t channels, int32_t block );

	int64_t packed_microsoft_frames ( int32_t channels, int32_t block );

	void packed_ima_block ( const uint8_t* block, int64_t at, int64_t count, clip& out );

	bool packed_microsoft_block ( const uint8_t* block, const uint8_t* pairs, int32_t pair_count, int64_t at, int64_t count, clip& out );

	void packed_apple_block ( const uint8_t* packet, int64_t at, int64_t count, float* out );

}