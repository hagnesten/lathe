#pragma once

#include "code/compile/front/unit/unit.h"
#include "code/compile/middle/long_reals/long_reals.h"

#define LONG_DOUBLES_PAIR 2

namespace code {

	bool longs_is ( const translation& t, int32_t type );

	bool longs_is_kind ( int32_t type );

	bool longs_known ( const translation& t, const operand& from );

	long_real longs_of ( const translation& t, const operand& from );

	operand longs_constant ( const translation& t, int32_t type, const long_real& value );

	void longs_bits ( const translation& t, const operand& from, int64_t& low, int64_t& high );

	operand longs_from_bits ( const translation& t, int32_t type, int64_t low, int64_t high );

	int32_t longs_lower ( translation& t, const operand& from );

	bool longs_convert ( const translation& t, const operand& from, int32_t type, operand& out );

	operand longs_missing ( translation& t, int32_t type, uint64_t payload, bool quiet );

	int32_t longs_size ( translation& t, ir_type width, int32_t value );

	int32_t longs_sign ( translation& t, ir_type width, int32_t value );

	int32_t longs_least ( translation& t, ir_type width );

	int32_t longs_returned ( translation& t, int32_t result );

}