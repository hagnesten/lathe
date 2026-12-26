#pragma once

#include "stock/essentials/integers/integers.h"
#include "sound/formats/opus/ranging/ranging.h"

#define OPUS_BANDS 21
#define OPUS_FINE_MOST 8

namespace sound {

	struct opus_shares {

		int32_t bits [ OPUS_BANDS ] = { };
		int32_t fine [ OPUS_BANDS ] = { };
		int32_t late [ OPUS_BANDS ] = { };
		int32_t most [ OPUS_BANDS ] = { };
		int32_t extra [ OPUS_BANDS ] = { };
		int32_t spare = 0;
		int32_t coded = 0;
		int32_t shared = 0;
		bool apart = false;
		int32_t kept = 0;

	};

	int32_t opus_edge ( int32_t band );

	int32_t opus_band_size ( int32_t band );

	const uint8_t* opus_costs ( int32_t band, int32_t scale );

	void opus_shares_most ( opus_shares& to, int32_t scale, int32_t channels );

	void opus_shares_make ( opus_shares& to, opus_range& from, int32_t first, int32_t end, int32_t trim, int32_t total, int32_t scale, int32_t channels );

	void opus_shares_split ( opus_shares& to, int32_t first, int32_t scale, int32_t channels );

}