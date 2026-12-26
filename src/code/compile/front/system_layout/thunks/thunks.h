#pragma once

#include "code/compile/front/unit/unit.h"

#define THUNKS_TARGET "__lathe_target"

namespace code {

	bool thunks_needed ( const moved_call& move );

	int32_t thunks_symbol ( translation& t, int32_t target, const moved_call& move );

	int32_t thunks_object ( translation& t, int32_t self, const moved_call& move );

	int32_t thunks_result ( translation& t, int32_t result, bool may_be_null, const moved_call& move );

	bool thunks_passes_on ( translation& t, int32_t function_index, const moved_call& move, bool through );

	void thunks_emit ( translation& t, int32_t function_index );

	void thunks_beside ( translation& t, int32_t function_index );

}