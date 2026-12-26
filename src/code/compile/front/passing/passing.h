#pragma once

#include "code/compile/front/unit/unit.h"

#define PASSING_WORD 8
#define PASSING_MOST_BYTES 16
#define PASSING_INTEGERS 6
#define PASSING_FLOATS 8
#define PASSING_STACK_ALIGN 16

namespace code {

	enum class passed_class : uint8_t {

		PADDING,
		CARRIED,
		FLOATS,
		INTEGERS

	};

	struct passed_stack {

		int64_t offset = 0;
		int32_t value = -1;
		int64_t size = 0;

	};

	struct passing_call {

		passing_state state;
		stock::list < int32_t > values;
		stock::list < passed_stack > stacked;

	};

	ir_type passing_integer ( int64_t size );

	int64_t passing_room ( int64_t size );

	int64_t passing_held ( const passed_shape& shape );

	int64_t passing_result_room ( const passed_shape& shape );

	bool passing_is_arm ( const translation& t );

	bool passing_placed ( translation& t, int32_t result, bool member );

	passed_shape passing_result_place ( translation& t, int32_t result, bool member );

	bool passing_opens ( const passing_state& state );

	bool passing_by_address ( translation& t, int32_t type );

	bool passing_copies_itself ( translation& t, int32_t type );

	bool passing_classify ( translation& t, int32_t type, int64_t offset, passed_class* classes );

	void passing_words ( translation& t, int32_t type, passed_shape& out );

	passed_shape passing_shape ( translation& t, int32_t type );

	bool passing_lanes ( const translation& t, int32_t type );

	bool passing_in_memory ( translation& t, int32_t result, bool member );

	ir_type passing_result ( translation& t, int32_t result, bool member );

	uint16_t passing_result_flags ( translation& t, int32_t result );

	passed_shape passing_flag ( );

	int32_t passing_returned ( translation& t, int32_t result, int32_t address );

	int32_t passing_keep ( translation& t, int32_t result, int32_t called );

	bool passing_floats ( ir_type word );

	passed_place passing_place ( passing_state& state, const passed_shape& shape );

	int32_t passing_take ( translation& t, const passed_shape& shape, bool used );

	void passing_give ( translation& t, passing_call& call, const passed_shape& shape, int32_t value );

	void passing_finish ( translation& t, passing_call& call );

	void passing_insert ( translation& t, int32_t at, bool placed );

}