#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/codecs/inflate/inflate.h"
#include "stock/containers/list/list.h"
#include "image/picture/picture.h"

#define WEBP_LOSSLESS_MARK 0x2F
#define WEBP_LOSSLESS_HEAD 5
#define WEBP_CODE_LENGTH_MOST 15
#define WEBP_CODE_FAST_BITS 8
#define WEBP_CODES_A_GROUP 5
#define WEBP_LITERALS 256
#define WEBP_LENGTHS 24
#define WEBP_DISTANCES 40
#define WEBP_NEAR_DISTANCES 120
#define WEBP_CACHE_BITS_MOST 11
#define WEBP_RESERVE_MOST 1048576

namespace image {

	struct webp_code {

		int32_t fast = 0;
		int32_t sorted = 0;
		int32_t single = -1;
		int32_t bits = 0;
		uint16_t counts [ WEBP_CODE_LENGTH_MOST + 1 ] = { };

	};

	struct webp_codes {

		stock::list < webp_code > codes;
		stock::list < uint16_t > fast;
		stock::list < uint16_t > sorted;

		bool add ( const stock::list < uint8_t >& lengths );

		bool read ( stock::inflate_bits& bits, int32_t symbols );

		bool read_lengths ( stock::inflate_bits& bits, stock::list < uint8_t >& lengths );

		bool symbol ( stock::inflate_bits& bits, int32_t which, int32_t& out ) const;

	};

	bool webp_lossless_size ( const uint8_t* bytes, int64_t size, int32_t& width, int32_t& height );

	bool webp_lossless_unpack ( const uint8_t* bytes, int64_t size, int32_t width, int32_t height, stock::list < uint32_t >& out );

	bool webp_entropy ( stock::inflate_bits& bits, int32_t width, int32_t height, bool whole, stock::list < uint32_t >& out );

	bool webp_amount ( stock::inflate_bits& bits, int32_t prefix, int32_t& out );

	int32_t webp_distance ( int32_t code, int32_t width );

	int32_t webp_blocks ( int32_t side, int32_t bits );

}