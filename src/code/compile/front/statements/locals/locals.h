#pragma once

#include "code/compile/front/unit/unit.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/declarations/specifiers/specifiers.h"

namespace code {

	void statements_declaration ( translation& t );

	void statements_register ( translation& t, int32_t variable_index, const declarator& named );

	void statements_elsewhere ( translation& t, const specifiers& given, declarator& named );

	bool statements_guided ( translation& t, const declarator& named, int32_t& made );

	int32_t statements_deduce ( translation& t, int32_t type, operand& value, int32_t place );

	bool statements_variable ( translation& t, const declarator& named, int32_t& made, bool constant );

	bool statements_taken ( translation& t, int32_t scope, int32_t name, int32_t type, int32_t place, bool parameters );

	void statements_only_once ( translation& t, int32_t name, int32_t type, int32_t place );

	void statements_name ( translation& t, int32_t index );

	int32_t statements_local ( translation& t, int32_t name, int32_t type, int32_t place );

	int32_t statements_adopt ( translation& t, int32_t name, int32_t type, const operand& value, int32_t place );

	int32_t statements_bind_reference ( translation& t, int32_t name, int32_t type, const operand& value, int32_t place );

	void statements_declare_from ( translation& t, int32_t declaration, const operand& value );

}