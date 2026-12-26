#pragma once

#include "code/compile/front/types/types.h"
#include "code/compile/middle/ir/ir.h"

#define SUPPLIED_COUNT 568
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
		SAME_BITS,
		LANES_SHUFFLED,
		LANES_CONVERTED,
		LANES_ROOT,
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
		ATOMIC_FENCE,
		REAL_SIZE,
		REAL_NOT_A_NUMBER,
		REAL_INFINITE,
		REAL_INFINITE_SIGN,
		REAL_FINITE,
		REAL_NORMAL,
		REAL_NEGATIVE,
		REAL_ORDER,
		REAL_CLASS,
		KNOWN,
		OBJECT_ROOM,
		ROOM,
		ROOM_ALIGNED,
		CALL_LINE,
		CALL_COLUMN,
		CALL_FILE,
		CALL_FUNCTION,
		CALL_SIGNATURE,
		CALL_PLACE,
		ATOMIC_OBJECT,
		ATOMIC_FLAG,
		ATOMIC_FREE,
		ATOMIC_PAIR,
		ATOMIC_RELEASE,
		ATOMIC_BARRIER,
		ADDRESS,
		ALIGNED,
		SAME_POINTER,
		ASSUMED,
		IGNORED,
		PREFETCH,
		TYPE_CLASS,
		EVALUATING,
		PADDING,
		COMPLEX_PAIR,
		COROUTINE_RESUME,
		COROUTINE_DESTROY,
		COROUTINE_DONE,
		COROUTINE_PROMISE,
		COROUTINE_NOTHING,
		EXCEPTION_CODE,
		EXCEPTION_PLACE,
		LEFT_EARLY,
		LIBRARY,
		LOCKED_SWAP,
		LOCKED_COMPARE,
		LOCKED_BEFORE,
		LOCKED_STEP,
		PLAIN_LOAD,
		PLAIN_STORE,
		BARRIER,
		BREAK,
		RETURN_PLACE,
		FIND_BIT,
		TEST_BIT,
		CHANGE_BIT,
		LOCKED_BIT,
		COUNT_BITS,
		HIGH_HALF,
		BOTH_HALVES,
		DIVIDE_PAIR,
		SHIFT_PAIR,
		ROTATE,
		CARRY,
		SIGN_BIT,
		WHOLE_SIZE,
		FIRST_BIT,
		ODD_BITS,
		SIGN_BITS

	};

	struct supplied_function {

		const char* name = "";
		supplied_kind kind = supplied_kind::STOP;
		ir_op op = ir_op::NOP;
		const char* shape = "";
		const char* library = "";

	};

	extern const supplied_function supplied_functions [ SUPPLIED_COUNT ];

	type_kind supplied_letter ( char letter );

	const supplied_function* supplied_named ( int32_t name );

}