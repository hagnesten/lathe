#pragma once

#include "stock/essentials/integers/integers.h"

#define ZSTD_STATE_BITS_MOST 9
#define ZSTD_SYMBOLS_MOST 53
#define ZSTD_LETTER_BITS_MOST 11
#define ZSTD_WEIGHT_BITS_MOST 6

namespace stock {

	struct zstd_bits {

		const uint8_t* bytes = nullptr;
		int64_t size = 0;
		int64_t left = 0;

		bool open ( const uint8_t* from, int64_t given );

		uint64_t peek ( int32_t count ) const;

		uint64_t take ( int32_t count );

	};

	struct zstd_state {

		uint16_t base = 0;
		uint8_t bits = 0;
		uint8_t symbol = 0;

	};

	struct zstd_states {

		zstd_state states [ 1 << ZSTD_STATE_BITS_MOST ];
		int32_t bits = -1;

		void make ( const int16_t* shares, int32_t symbols, int32_t accuracy );

		bool read ( const uint8_t*& at, const uint8_t* end, int32_t symbols, int32_t accuracy_most );

	};

	struct zstd_letter {

		uint8_t letter = 0;
		uint8_t bits = 0;

	};

	struct zstd_letters {

		zstd_letter letters [ 1 << ZSTD_LETTER_BITS_MOST ];
		int32_t bits = 0;

		bool make ( uint8_t* weights, int32_t count );

		bool read ( const uint8_t*& at, const uint8_t* end );

		bool unpack ( const uint8_t* from, int64_t size, uint8_t* out, int64_t count ) const;

	};

	int32_t zstd_weights ( const uint8_t* from, int64_t size, uint8_t* weights );

}