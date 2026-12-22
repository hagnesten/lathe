#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "sound/formats/bits/bits.h"

#define FLAC_CHANNELS_MOST 8
#define FLAC_BLOCK_MOST 65536
#define FLAC_ORDER_MOST 32
#define FLAC_LEFT_SIDE 8
#define FLAC_SIDE_RIGHT 9
#define FLAC_MIDDLE_SIDE 10

namespace sound {

	struct flac_facts {

		int32_t sample_rate = 0;
		int32_t channels = 0;
		int32_t bits = 0;
		int64_t frames = 0;

	};

	struct flac_block {

		int32_t frames = 0;
		int32_t arrangement = 0;
		int32_t bits = 0;
		stock::list < int64_t > samples [ FLAC_CHANNELS_MOST ];

	};

	bool flac_frame ( bit_reader& from, const flac_facts& facts, flac_block& out );

	bool flac_heading ( bit_reader& from, const flac_facts& facts, flac_block& out );

	bool flac_channel ( bit_reader& from, int32_t bits, int32_t count, int64_t* out );

	bool flac_predict ( bit_reader& from, int32_t bits, int32_t count, int32_t order, const int32_t* weights, int32_t shift, int64_t* out );

	bool flac_leftovers ( bit_reader& from, int32_t count, int32_t order, int64_t* out );

	void flac_unmix ( flac_block& block );

	uint8_t flac_sum_8 ( const uint8_t* bytes, int64_t size );

	uint16_t flac_sum_16 ( const uint8_t* bytes, int64_t size );

}