#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/avc/bits/bits.h"
#include "films/avc/tables/codes/codes.h"

#define AVC_TOKEN_LEADS 16
#define AVC_TOKEN_TAILS 8
#define AVC_ZERO_BITS 9
#define AVC_ZERO_SMALL_BITS 3
#define AVC_ZERO_WIDE_BITS 5
#define AVC_RUN_BITS 11
#define AVC_BLOCK_MOST 16

namespace films {

	struct avc_word {

		uint8_t length = 0;
		uint8_t value = 0;

	};

	struct avc_words {

		avc_word tokens [ 6 ] [ AVC_TOKEN_LEADS ] [ AVC_TOKEN_TAILS ];
		avc_word plain [ 64 ];
		avc_word zeros [ 15 ] [ 1 << AVC_ZERO_BITS ];
		avc_word zeros_small [ 3 ] [ 1 << AVC_ZERO_SMALL_BITS ];
		avc_word zeros_wide [ 7 ] [ 1 << AVC_ZERO_WIDE_BITS ];
		avc_word runs [ 7 ] [ 1 << AVC_RUN_BITS ];

	};

	void avc_words_make ( avc_words& to );

	void avc_words_fill ( avc_word* to, int32_t width, const avc_code* from, int32_t count );

	int32_t avc_word_read ( avc_bits& from, const avc_word* in, int32_t width );

	int32_t avc_token_read ( avc_bits& from, const avc_words& in, int32_t around );

	int32_t avc_block_read ( avc_bits& from, const avc_words& in, int32_t around, int32_t most, int32_t* levels );

}