#include "base/crc/crc.h"
#include "base/endian/endian.h"

constinit const base::crc_rows base::crc32_rows = base::crc_rows_make ( CRC_POLYNOMIAL_ZLIB );
constinit const base::crc_rows base::crc32c_rows = base::crc_rows_make ( CRC_POLYNOMIAL_CASTAGNOLI );

uint32_t base::crc_run ( const crc_rows& rows, uint32_t state, const void* data, int64_t size ) {

	const uint8_t* at = static_cast < const uint8_t* > ( data );

	while ( size >= 8 ) {

		uint64_t word = read_le64 ( at ) ^ state;

		state = rows.rows [ 7 ] [ word & 0xFF ] ^ rows.rows [ 6 ] [ ( word >> 8 ) & 0xFF ] ^ rows.rows [ 5 ] [ ( word >> 16 ) & 0xFF ] ^ rows.rows [ 4 ] [ ( word >> 24 ) & 0xFF ] ^ rows.rows [ 3 ] [ ( word >> 32 ) & 0xFF ] ^ rows.rows [ 2 ] [ ( word >> 40 ) & 0xFF ] ^ rows.rows [ 1 ] [ ( word >> 48 ) & 0xFF ] ^ rows.rows [ 0 ] [ word >> 56 ];
		at += 8;
		size -= 8;

	}

	while ( size > 0 ) {

		state = ( state >> 8 ) ^ rows.rows [ 0 ] [ ( state ^ *at++ ) & 0xFF ];
		size--;

	}

	return state;

}

uint32_t base::crc32 ( const void* data, int64_t size, uint32_t before ) {

	return ~crc_run ( crc32_rows, ~before, data, size );

}

uint32_t base::crc32c ( const void* data, int64_t size, uint32_t before ) {

	return ~crc_run ( crc32c_rows, ~before, data, size );

}