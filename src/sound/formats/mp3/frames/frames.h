#pragma once

#include "stock/essentials/integers/integers.h"
#include "sound/formats/bits/bits.h"

#define MP3_LINES 576
#define MP3_RATES 9
#define MP3_JOINT 1
#define MP3_MONO 3
#define MP3_BLOCK_SHORT 2
#define MP3_FREE_MOST 5762

namespace sound {

	struct mp3_frame {

		int32_t rate_index = 0;
		int32_t sample_rate = 0;
		int32_t channels = 0;
		int32_t bytes = 0;
		int32_t head_bytes = 0;
		int32_t side_bytes = 0;
		int32_t granules = 0;
		int32_t free_bytes = 0;
		bool halved = false;
		bool middle = false;
		bool intensity = false;

	};

	struct mp3_part {

		int32_t bits = 0;
		int32_t big_values = 0;
		int32_t gain = 0;
		int32_t packing = 0;
		int32_t block = 0;
		int32_t selects [ 3 ] = { };
		int32_t regions [ 2 ] = { };
		int32_t window_gains [ 3 ] = { };
		bool mixed = false;
		bool raised = false;
		bool coarse = false;
		bool flat_quads = false;

	};

	struct mp3_side {

		int32_t back = 0;
		uint32_t shared [ 2 ] = { };
		mp3_part parts [ 2 ] [ 2 ];

	};

	bool mp3_frame_read ( const uint8_t* bytes, int64_t size, mp3_frame& out, int32_t free_bytes = 0 );

	int32_t mp3_free_bytes ( const uint8_t* bytes, int64_t size, int32_t from );

	bool mp3_side_read ( const uint8_t* bytes, const mp3_frame& frame, mp3_side& out );

	void mp3_part_read ( bit_reader& from, const mp3_frame& frame, mp3_part& out );

	const int16_t* mp3_long_bands ( int32_t rate_index );

	const int16_t* mp3_short_bands ( int32_t rate_index );

}