#pragma once

#include "stock/essentials/integers/integers.h"

#define BITS_PEEKED 57

namespace sound {

	struct bit_reader {

		const uint8_t* bytes = nullptr;
		int64_t size = 0;
		int64_t at = 0;

	};

	uint64_t bits_peek ( const bit_reader& from );

	uint32_t bits_take ( bit_reader& from, int32_t count );

	int64_t bits_take_signed ( bit_reader& from, int32_t count );

	bool bits_zeros ( bit_reader& from, int64_t& out );

	bool bits_spent ( const bit_reader& from );

}