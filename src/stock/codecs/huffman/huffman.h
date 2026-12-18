#pragma once

#include "stock/essentials/integers/integers.h"

#define HUFFMAN_SYMBOLS_MOST 320
#define HUFFMAN_LENGTH_MOST 15

namespace stock {

	enum class huffman_shape : int32_t {

		EMPTY,
		COMPLETE,
		SHORT,
		OVER

	};

	struct huffman_leaf {

		int64_t weight = 0;
		int32_t symbol = 0;
		int32_t parent = 0;
		int32_t length = 0;

	};

	void huffman_lengths ( const int32_t* counts, int32_t symbols, int32_t limit, uint8_t* lengths );

	void huffman_codes ( const uint8_t* lengths, int32_t symbols, uint16_t* codes );

	huffman_shape huffman_shape_of ( const uint8_t* lengths, int32_t symbols );

	uint16_t huffman_reverse ( uint16_t code, int32_t length );

}