#pragma once

#include "code/compile/front/supplied/supplied.h"
#include "code/compile/front/unit/unit.h"

#define FIXED_CALLS_POWER "__powidf2"

namespace code {

	operand fixed_calls ( translation& t, const supplied_function& called, int32_t place );

	int32_t fixed_calls_type ( translation& t, const char*& shape );

	operand fixed_calls_library ( translation& t, const supplied_function& called, int32_t result, stock::list < operand >& given, int32_t place );

	void fixed_calls_name ( const translation& t, const supplied_function& called, stock::writer& out );

	int32_t fixed_calls_find ( translation& t, const supplied_function& called, int32_t type, int32_t place );

	int32_t fixed_calls_lower ( translation& t, const supplied_function& called, ir_type result, const stock::list < int32_t >& values, ir_type last );

	int32_t fixed_calls_fit ( translation& t, int32_t value, ir_type from, ir_type to );

	int32_t fixed_calls_find_bit ( translation& t, ir_op op, int32_t index, int32_t value, ir_type width );

	int32_t fixed_calls_test_bit ( translation& t, int32_t words, int32_t index, ir_type width, supplied_kind kind, ir_op op );

	int32_t fixed_calls_count_bits ( translation& t, ir_op op, int32_t value, ir_type width );

	int32_t fixed_calls_divide_pair ( translation& t, int32_t high, int32_t low, int32_t divisor, int32_t rest );

	int32_t fixed_calls_shift_pair ( translation& t, ir_op op, int32_t low, int32_t high, int32_t by );

	int32_t fixed_calls_rotate ( translation& t, ir_op op, int32_t value, int32_t by, ir_type width, ir_type count );

	int32_t fixed_calls_carry ( translation& t, ir_op op, int32_t carried, int32_t left, int32_t right, int32_t out, ir_type width );

}