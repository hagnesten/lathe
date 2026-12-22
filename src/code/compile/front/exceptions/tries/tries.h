#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	struct thrown_room {

		int32_t size = -1;
		int32_t object = -1;
		int32_t depth = 0;

	};

	void tries_statement ( translation& t );

	int32_t tries_open ( translation& t, int32_t place );

	void tries_close ( translation& t, int32_t index, bool passes_on );

	void tries_catch ( translation& t, int32_t index, int32_t after, bool passes_on );

	thrown_room tries_room ( translation& t );

	void tries_launch ( translation& t, const thrown_room& room, int32_t type, const operand& value, int32_t place );

	void tries_raise ( translation& t, const char* name, int32_t first, int32_t second );

	int32_t tries_pointer ( translation& t, int32_t type, int32_t pointer );

	int32_t tries_caught_type ( translation& t, int32_t type, int32_t& flags );

	void tries_name ( translation& t, int32_t name, int32_t type, int32_t object, int32_t place );

	operand tries_throw ( translation& t );

}