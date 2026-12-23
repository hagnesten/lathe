#pragma once

#include "code/compile/front/supplied/supplied.h"
#include "code/compile/front/unit/unit.h"

#define GUARDS_UNWINDING -1

namespace code {

	bool guards_written ( const translation& t, int32_t function_index );

	void guards_check ( translation& t, int32_t place );

	void guards_statement ( translation& t );

	void guards_open ( translation& t, int32_t index );

	int32_t guards_pad ( translation& t );

	void guards_body ( translation& t, int32_t index );

	void guards_except ( translation& t, int32_t index, int32_t filter );

	void guards_finally ( translation& t, int32_t index, int32_t landing );

	void guards_go ( translation& t, int32_t index, int32_t state, int32_t next );

	void guards_lift_stack ( translation& t, int32_t index );

	void guards_run ( translation& t, int32_t index );

	void guards_leave ( translation& t );

	void guards_back ( translation& t, int32_t from );

	void guards_finish ( translation& t );

	operand guards_supplied ( translation& t, supplied_kind kind, int32_t place );

}