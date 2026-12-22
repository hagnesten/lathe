#pragma once

#include "code/compile/front/types/types.h"
#include "code/compile/middle/ir/ir.h"

#define SUPPLIED_COUNT 65
#define SUPPLIED_STRICT_ORDER 5

namespace code {

	enum class supplied_kind : uint8_t {

		OFFSET,
		SQUARE_ROOT,
		INFINITE,
		NOT_A_NUMBER,
		EXPECT,
		STOP,
		FAST_FAIL,
		COPYABLE,
		DESTRUCTIBLE,
		SAME_BITS,
		BITS,
		CHECKED,
		FRAME,
		REST_START,
		REST_NEXT,
		REST_COPY,
		REST_END,
		PAUSE,
		THREAD_BLOCK,
		ATOMIC_LOAD,
		ATOMIC_STORE,
		ATOMIC_SWAP,
		ATOMIC_COMPARE,
		ATOMIC_BEFORE,
		ATOMIC_AFTER,
		ATOMIC_FENCE

	};

	struct supplied_function {

		const char* name = "";
		supplied_kind kind = supplied_kind::STOP;
		ir_op op = ir_op::NOP;
		type_kind given = type_kind::NONE;
		type_kind result = type_kind::NONE;

	};

	extern const supplied_function supplied_functions [ SUPPLIED_COUNT ];

	const supplied_function* supplied_named ( int32_t name );

}