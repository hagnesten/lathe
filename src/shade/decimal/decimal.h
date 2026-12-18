#pragma once

#include "stock/essentials/integers/integers.h"

#define DECIMAL_LIMBS 28
#define DECIMAL_DIGITS_MOST 40

namespace shade {

	struct decimal_big {

		uint32_t limbs [ DECIMAL_LIMBS ] = { };
		int32_t used = 0;

	};

	void decimal_times_small ( decimal_big& value, uint32_t by, uint32_t plus );

	void decimal_shift_up ( decimal_big& value, int32_t bits );

	int32_t decimal_bits ( const decimal_big& value );

	int32_t decimal_compare ( const decimal_big& a, const decimal_big& b );

	void decimal_subtract ( decimal_big& from, const decimal_big& amount );

	bool decimal_bit ( const decimal_big& value, int32_t at );

	void decimal_divide ( const decimal_big& top, const decimal_big& bottom, decimal_big& quotient, bool& left_over );

	float decimal_round ( const decimal_big& value, int32_t shift, bool sticky, bool& too_large );

	bool decimal_read ( const char* letters, int32_t size, float& out );

}