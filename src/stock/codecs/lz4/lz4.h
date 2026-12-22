#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define LZ4_MATCH_LEAST 4
#define LZ4_LONG 15
#define LZ4_TABLE_BITS 14
#define LZ4_BACK_MOST 65535
#define LZ4_LAST_PLAIN 5
#define LZ4_LAST_MATCH 12

namespace stock {

	bool lz4_length ( const uint8_t* bytes, int64_t size, int64_t& at, int64_t& length );

	void lz4_length_put ( int64_t length, list < uint8_t >& out );

	void lz4_piece_put ( const uint8_t* plain, int64_t amount, int64_t back, int64_t repeat, list < uint8_t >& out );

	void lz4_pack ( const uint8_t* bytes, int64_t size, list < uint8_t >& out );

	bool lz4_open ( const uint8_t* bytes, int64_t size, int64_t most, list < uint8_t >& out );

}