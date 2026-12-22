#pragma once

#include "code/compile/front/initialize/initialize.h"

namespace code {

	struct comparison {

		uint32_t mark = 0;
		int32_t result = 0;
		int32_t place = 0;

	};

	uint32_t comparisons_mark ( const translation& t, int32_t function_index );

	int32_t comparisons_category ( const translation& t, const char* name );

	int32_t comparisons_rank ( translation& t, int32_t type );

	bool comparisons_truth ( translation& t, const operand& given, int32_t place, int32_t& value );

	bool comparisons_value ( translation& t, int32_t category, const char* name, int64_t& value );

	operand comparisons_pick ( translation& t, int32_t category, int32_t equal, int32_t less, int32_t greater, int32_t place );

	operand comparisons_order ( translation& t, const operand& given_left, const operand& given_right, int32_t place );

	operand comparisons_pair ( translation& t, const comparison& how, const operand& left, const operand& right );

	bool comparisons_settle ( translation& t, int32_t function_index );

	void comparisons_check ( translation& t, int32_t function_index );

	void comparisons_refuse ( translation& t, int32_t function_index, int32_t place );

	void comparisons_part ( translation& t, const comparison& how, const operand& left, const operand& right );

	void comparisons_write ( translation& t, int32_t function_index );

	void comparisons_imply_equal ( translation& t, int32_t record_index );

}