#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	void statements_while ( translation& t );

	void statements_do ( translation& t );

	void statements_for ( translation& t );

	bool statements_range_ends ( translation& t, const operand& range, int32_t place, operand& first, operand& last );

	void statements_range_for ( translation& t, int32_t declaration, int32_t colon, int32_t close );

	void statements_loop_body ( translation& t, int32_t exit, int32_t step );

	void statements_loop_body_at ( translation& t, int32_t exit, int32_t step, int32_t break_depth, int32_t continue_depth );

}