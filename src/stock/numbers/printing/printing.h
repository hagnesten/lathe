#pragma once

#include "stock/essentials/integers/integers.h"

#define PRINT_REAL_ROOM 32
#define PRINT_PLAIN_LEAST -6
#define PRINT_PLAIN_MOST 20
#define PRINT_DOUBLE_BITS 53
#define PRINT_DOUBLE_LEAST -1074
#define PRINT_FLOAT_BITS 24
#define PRINT_FLOAT_LEAST -149

namespace stock {

	struct print_digits {

		uint64_t digits = 0;
		int32_t exponent = 0;
		bool negative = false;
		bool infinite = false;
		bool undefined = false;

	};

	struct print_scaled {

		uint64_t whole = 0;
		bool exact = false;

	};

	int32_t print_log10_two ( int32_t power );

	int32_t print_digit_count ( uint64_t value );

	uint64_t print_window ( const uint64_t* words, int32_t at );

	print_scaled print_scale ( uint64_t bound, int32_t twos, int32_t tens );

	print_digits print_shortest ( uint64_t mantissa, int32_t twos, bool lower_closer );

	print_digits print_split ( uint64_t bits, int32_t mantissa, int32_t least, int32_t width );

	print_digits shortest ( double value );

	print_digits shortest ( float value );

	int32_t print_text ( const print_digits& found, char* into );

	int32_t print_real ( double value, char* into );

	int32_t print_real ( float value, char* into );

}