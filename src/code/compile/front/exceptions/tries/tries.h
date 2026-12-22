#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	void tries_statement ( translation& t );

	int32_t tries_open ( translation& t, int32_t place );

	void tries_close ( translation& t, int32_t index, bool passes_on );

	void tries_catch ( translation& t, int32_t index, int32_t after, bool passes_on );

	void tries_raise ( translation& t, const char* name, int32_t first, int32_t second );

	int32_t tries_caught_type ( translation& t, int32_t type, int32_t& flags );

	void tries_name ( translation& t, int32_t name, int32_t type, int32_t object, int32_t place );

	operand tries_throw ( translation& t );

}