#pragma once

#include "code/compile/front/unit/unit.h"
#include "code/compile/front/reader/reader.h"

#define EXTRAS_ORDERED ".CRT$XCC."

namespace code {

	void extras_function ( translation& t, int32_t function_index, const attribute_set& marks );

	void extras_symbol ( translation& t, int32_t symbol, const attribute_set& marks, int32_t place );

	int32_t extras_target ( translation& t, const stock::text& name );

	void extras_close ( translation& t );

	void extras_starter ( translation& t, int32_t aimed, int32_t order, int32_t place );

	int32_t extras_leaver ( translation& t, int32_t aimed );

	void extras_cleanup ( translation& t, int32_t variable_index, int32_t token, int32_t place );

	bool extras_may_lack ( const translation& t, int32_t symbol );

	int32_t extras_slot ( translation& t, int32_t symbol );

	void extras_run ( translation& t, const cleanup_entry& one, int32_t place );

}