#pragma once

#include "stock/essentials/integers/integers.h"

#define CRC_POLYNOMIAL_ZLIB 0xEDB88320u
#define CRC_POLYNOMIAL_CASTAGNOLI 0x82F63B78u

namespace stock {

	struct crc_rows {

		uint32_t rows [ 8 ] [ 256 ] = { };

	};

	constexpr crc_rows crc_rows_make ( uint32_t polynomial ) {

		crc_rows made;

		for ( uint32_t i = 0; i < 256; i++ ) {

			uint32_t value = i;

			for ( int32_t bit = 0; bit < 8; bit++ )
				value = ( value >> 1 ) ^ ( ( value & 1 ) != 0 ? polynomial : 0 );

			made.rows [ 0 ] [ i ] = value;

		}

		for ( int32_t row = 1; row < 8; row++ )
			for ( uint32_t i = 0; i < 256; i++ )
				made.rows [ row ] [ i ] = ( made.rows [ row - 1 ] [ i ] >> 8 ) ^ made.rows [ 0 ] [ made.rows [ row - 1 ] [ i ] & 0xFF ];

		return made;

	}

	extern const crc_rows crc32_rows;
	extern const crc_rows crc32c_rows;

	uint32_t crc_run ( const crc_rows& rows, uint32_t state, const void* data, int64_t size );

	uint32_t crc32 ( const void* data, int64_t size, uint32_t before = 0 );

	uint32_t crc32c ( const void* data, int64_t size, uint32_t before = 0 );

}