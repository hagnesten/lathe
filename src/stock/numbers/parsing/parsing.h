#pragma once

#include "stock/essentials/integers/integers.h"

#define SCAN_HEAD_DIGITS 19
#define SCAN_BIG_DIGITS 800
#define SCAN_POWER_MOST 308
#define SCAN_EXPONENT_MOST 100000000000ll
#define SCAN_DOUBLE_BITS 53
#define SCAN_DOUBLE_LEAST -1022
#define SCAN_FLOAT_BITS 24
#define SCAN_FLOAT_LEAST -126

namespace stock {

	struct scanned {

		int32_t used = 0;
		bool fine = false;
		bool range = false;

	};

	struct scan_decimal {

		const char* from = nullptr;
		const char* until = nullptr;
		int32_t whole = 0;
		int64_t exponent = 0;
		uint64_t head = 0;
		int64_t power = 0;
		bool more = false;
		bool negative = false;
		bool infinite = false;
		bool undefined = false;
		bool nothing = false;
		int32_t used = 0;

	};

	bool scan_digit ( char letter );

	int32_t scan_hex_digit ( char letter );

	scanned scan_digits ( const char* letters, int32_t size, uint64_t most, uint64_t& value );

	scanned scan_hex_digits ( const char* letters, int32_t size, uint64_t most, uint64_t& value );

	scanned scan_signed ( const char* letters, int32_t size, uint64_t most, bool hex, int64_t& value );

	scanned scan_natural ( const char* letters, int32_t size, uint64_t& value );

	scanned scan_natural ( const char* letters, int32_t size, uint32_t& value );

	scanned scan_number ( const char* letters, int32_t size, int64_t& value );

	scanned scan_number ( const char* letters, int32_t size, int32_t& value );

	scanned scan_hex ( const char* letters, int32_t size, uint64_t& value );

	scanned scan_hex ( const char* letters, int32_t size, uint32_t& value );

	scanned scan_hex ( const char* letters, int32_t size, int64_t& value );

	scanned scan_hex ( const char* letters, int32_t size, int32_t& value );

	scan_decimal scan_split ( const char* letters, int32_t size );

	int32_t scan_exact ( const scan_decimal& parts, uint64_t binary, int32_t twos );

	uint64_t scan_binary ( const scan_decimal& parts, int32_t mantissa, int32_t least );

	scanned scan_real ( const char* letters, int32_t size, double& value );

	scanned scan_real ( const char* letters, int32_t size, float& value );

}