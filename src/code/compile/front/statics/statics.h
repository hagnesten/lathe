#pragma once

#include "code/compile/front/unit/unit.h"
#include "code/compile/front/declarations/declarations.h"

#define STATICS_UNSTARTED 0
#define STATICS_STARTING 1
#define STATICS_DONE 2

namespace code {

	void statics_local ( translation& t, const specifiers& given );

	void statics_one ( translation& t, const specifiers& given, declarator& named );

	int32_t statics_data ( translation& t, const stock::writer& name, int64_t size, int32_t align, int32_t owner );

	bool statics_constant ( translation& t, int32_t symbol, int32_t type, int32_t place );

	void statics_guarded ( translation& t, int32_t variable_index, int32_t symbol, int32_t type, bool has_initializer, int32_t place );

	void statics_at_exit ( translation& t, int32_t variable_index, int32_t place );

	int32_t statics_destroyer ( translation& t, int32_t variable_index, int32_t place );

	void statics_emit_destroyer ( translation& t, int32_t function_index );

	int32_t statics_nothing ( translation& t );

}