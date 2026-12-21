#pragma once

#include "code/compile/front/unit/unit.h"
#include "code/compile/front/declarations/declarators/declarators.h"

namespace code {

	void statements_declaration ( translation& t );

	bool statements_variable ( translation& t, const declarator& named, int32_t& made );

	int32_t statements_local ( translation& t, int32_t name, int32_t type, int32_t place );

	int32_t statements_adopt ( translation& t, int32_t name, int32_t type, const operand& value, int32_t place );

	int32_t statements_bind_reference ( translation& t, int32_t name, int32_t type, const operand& value, int32_t place );

	void statements_declare_from ( translation& t, int32_t declaration, const operand& value );

}