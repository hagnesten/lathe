#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define LITERALS_MOST_EXPONENT 100000

namespace code {

	enum class literal_encoding : uint8_t {

		PLAIN,
		WIDE,
		UTF8,
		UTF16,
		UTF32

	};

	enum class literal_result : uint8_t {

		FINE,
		MALFORMED,
		TOO_LARGE

	};

	literal_result literals_hex_real ( const char* letters, int32_t size, int32_t precision, int32_t least, int32_t most, uint64_t& bits );

	literal_result literals_hex_double ( const char* letters, int32_t size, double& out );

	literal_result literals_hex_float ( const char* letters, int32_t size, float& out );

	literal_encoding literals_encoding_of ( const char* letters, int32_t size );

	int32_t literals_unit_size ( literal_encoding encoding, int32_t wide );

	bool literals_code_points ( const char* letters, int32_t size, stock::list < uint32_t >& out );

	bool literals_encode ( const stock::list < uint32_t >& points, literal_encoding encoding, int32_t wide, stock::list < uint8_t >& out );

	int64_t literals_units ( const char* letters, int32_t size, literal_encoding encoding, int32_t wide );

}