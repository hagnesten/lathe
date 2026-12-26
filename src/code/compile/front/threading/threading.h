#pragma once

#include "code/compile/front/unit/unit.h"

#define THREADING_START "(start threads)"
#define THREADING_STARTED "(start threads)@started"
#define THREADING_SECTION ".CRT$XDU"
#define THREADING_LEAVE_LINUX "__cxa_thread_atexit"
#define THREADING_LEAVE_WINDOWS "__tlregdtor"

namespace code {

	bool threading_is ( const translation& t, int32_t symbol );

	int32_t threading_address ( translation& t, int32_t symbol );

	int32_t threading_guard ( translation& t, const stock::writer& name, int32_t owner );

	int32_t threading_variable_guard ( translation& t, int32_t symbol );

	int32_t threading_entry ( translation& t, int32_t variable_index );

	int32_t threading_unit ( translation& t );

	void threading_list ( translation& t, int32_t variable_index, int32_t starter );

	void threading_alone ( translation& t, int32_t variable_index, int32_t starter );

	void threading_start ( translation& t, int32_t variable_index, int32_t starter );

	void threading_run ( translation& t, int32_t guard, int32_t symbol );

	void threading_ready ( translation& t, int32_t variable_index );

	void threading_local ( translation& t, int32_t variable_index, int32_t type, bool has_initializer, int32_t place );

	void threading_leave ( translation& t, int32_t destroyer );

	void threading_emit ( translation& t, int32_t function_index );

}