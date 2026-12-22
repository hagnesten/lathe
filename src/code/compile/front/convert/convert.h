#pragma once

#include "code/compile/front/unit/unit.h"

#define CONVERT_EXACT 0
#define CONVERT_PROMOTION 1
#define CONVERT_STANDARD 2
#define CONVERT_USER 3
#define CONVERT_REST 4
#define CONVERT_NONE -1
#define CONVERT_MOST_BASE_DEPTH 64

namespace code {

	operand convert_constant ( int32_t type, int64_t number );

	operand convert_real ( int32_t type, double real );

	operand convert_bool ( bool value );

	operand convert_zero ( translation& t, int32_t type );

	operand convert_value ( translation& t, const operand& from );

	int32_t convert_materialize ( translation& t, const operand& from );

	operand convert_address ( translation& t, const operand& from );

	int64_t convert_wrap ( const translation& t, int64_t value, int32_t type );

	bool convert_counts ( const translation& t, int32_t type );

	int32_t convert_promote ( translation& t, int32_t type );

	int32_t convert_common ( translation& t, int32_t a, int32_t b );

	operand convert_to ( translation& t, const operand& from, int32_t to, int32_t place, bool cast );

	bool convert_only_qualifies ( translation& t, int32_t from, int32_t to );

	int32_t convert_standard_rank ( translation& t, const operand& from, int32_t to );

	int32_t convert_find_conversion ( translation& t, int32_t record_index, int32_t to, bool allow_explicit );

	void convert_find_in ( translation& t, int32_t record_index, int32_t target, bool allow_explicit, int32_t& best, int32_t& best_rank, int32_t depth );

	operand convert_call_conversion ( translation& t, const operand& given, int32_t function_index, int32_t place );

	bool convert_is_null ( const translation& t, const operand& from );

	bool convert_condition ( translation& t, const operand& from, int32_t place, int32_t& value, int32_t& known );

	operand convert_from_condition ( translation& t, int32_t value, int32_t known );

	int32_t convert_bool_value ( translation& t, const operand& from, int32_t place );

	operand convert_arithmetic ( translation& t, const operand& from, int32_t to );

	double convert_float_value ( const translation& t, const operand& from );

	int64_t convert_float_to_integer ( double value, int32_t size, bool is_signed );

	bool convert_same_unqualified ( translation& t, int32_t a, int32_t b );

	bool convert_base_offset ( translation& t, int32_t from, int32_t to, bool both_ways, int64_t& offset );

	bool convert_virtual_path ( translation& t, int32_t from, int32_t to );

	int32_t convert_null_safe ( translation& t, int32_t pointer, int32_t from, int32_t to );

	int32_t convert_base_address ( translation& t, int32_t address, int32_t from, int32_t to );

}