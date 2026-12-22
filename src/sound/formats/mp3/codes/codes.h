#pragma once

#include "stock/essentials/integers/integers.h"
#include "sound/formats/bits/bits.h"

#define MP3_CODE_TABLES 15
#define MP3_CODES 1378
#define MP3_SELECTS 32

namespace sound {

	struct mp3_code_table {

		int32_t select = 0;
		int32_t side = 0;
		int32_t first = 0;

	};

	struct mp3_codes {

		int16_t nodes [ MP3_CODES * 2 ] [ 2 ] = { };
		int16_t quads [ 32 ] [ 2 ] = { };
		int16_t roots [ MP3_SELECTS ] = { };
		int8_t linear [ MP3_SELECTS ] = { };

	};

	void mp3_codes_make ( mp3_codes& out );

	void mp3_codes_add ( int16_t ( *nodes ) [ 2 ], int32_t root, int32_t& used, uint32_t code, int32_t value );

	int32_t mp3_codes_walk ( const int16_t ( *nodes ) [ 2 ], int32_t root, bit_reader& from );

	void mp3_codes_pair ( const mp3_codes& codes, int32_t select, bit_reader& from, int32_t out [ 2 ] );

	int32_t mp3_codes_quad ( const mp3_codes& codes, bool flat, bit_reader& from );

}