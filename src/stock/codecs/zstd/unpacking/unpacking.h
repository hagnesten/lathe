#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/codecs/zstd/entropy/entropy.h"
#include "stock/containers/list/list.h"

#define ZSTD_MAGIC 0xFD2FB528u
#define ZSTD_SKIP_MAGIC 0x184D2A50u
#define ZSTD_BLOCK_MOST 131072

namespace stock {

	struct zstd_field {

		zstd_states states;
		const int16_t* usual = nullptr;
		int32_t usual_bits = 0;
		int32_t symbols = 0;
		int32_t bits_most = 0;
		int32_t now = 0;

		bool read ( int32_t mode, const uint8_t*& at, const uint8_t* end );

		const zstd_state& state ( ) const;

		void step ( zstd_bits& from );

	};

	struct zstd_frame {

		list < uint8_t >* out = nullptr;
		int64_t most = 0;
		int64_t start = 0;
		uint8_t letters [ ZSTD_BLOCK_MOST ];
		int32_t letter_count = 0;
		zstd_letters code;
		zstd_field runs;
		zstd_field offsets;
		zstd_field matches;
		int64_t recent [ 3 ] = { 1, 4, 8 };

		zstd_frame ( );

		bool literals ( const uint8_t*& at, const uint8_t* end );

		bool sequences ( const uint8_t* at, const uint8_t* end );

		int64_t offset ( uint64_t value, bool no_run );

		bool block ( const uint8_t* at, int64_t size );

		bool read ( const uint8_t*& at, const uint8_t* end );

	};

	bool zstd_unpack ( const uint8_t* from, int64_t size, int64_t most, list < uint8_t >& out );

}