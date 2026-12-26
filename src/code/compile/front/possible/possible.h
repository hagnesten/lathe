#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	struct possible_answer {

		bool holds = true;
		bool throws = false;
		bool trivial = true;

	};

	struct own_kinds {

		bool copies = false;
		bool moves = false;

	};

	void possible_join ( possible_answer& into, const possible_answer& part );

	operand possible_value ( const translation& t, int32_t type );

	own_kinds possible_declared ( translation& t, int32_t record_index, int32_t symbol );

	int32_t possible_resolved ( translation& t, int32_t symbol, const operand& object, const operand* arguments, int32_t count, int32_t place );

	bool possible_allowed ( translation& t, int32_t function_index, int32_t type, int32_t place );

	possible_answer possible_call ( translation& t, int32_t function_index, const operand& object, const operand* arguments, int32_t count, int32_t place );

	possible_answer possible_destroy ( translation& t, int32_t type );

	bool possible_start_throws ( translation& t, int32_t record_index, int32_t field_index, int32_t place );

	possible_answer possible_default ( translation& t, int32_t type, int32_t place );

	bool possible_takes_const ( translation& t, int32_t record_index, int32_t chosen, bool assigning );

	operand possible_source ( translation& t, int32_t record_index, int32_t chosen, const operand& given, bool assigning, int32_t place );

	possible_answer possible_members ( translation& t, int32_t record_index, const operand& given, bool assigning, int32_t place );

	possible_answer possible_copy ( translation& t, int32_t type, const operand& given, bool assigning, int32_t place );

	possible_answer possible_construct ( translation& t, int32_t type, const operand* arguments, int32_t count, int32_t place );

	possible_answer possible_spread ( translation& t, int32_t record_index, const operand* arguments, int32_t count, int32_t place );

	possible_answer possible_convert ( translation& t, const operand& given, int32_t type, int32_t place );

	void possible_say_unassignable ( translation& t, int32_t type, int32_t place );

	possible_answer possible_assign ( translation& t, const operand& to, const operand& from, int32_t place );

}