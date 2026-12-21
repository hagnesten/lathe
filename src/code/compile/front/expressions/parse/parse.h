#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	operand expressions_parse ( translation& t );

	operand expressions_assignment ( translation& t );

	operand expressions_conditional ( translation& t );

	bool expressions_constant ( translation& t, operand& out );

	operand expressions_binary ( translation& t, int32_t least );

	operand expressions_combine ( translation& t, uint32_t mark, const operand& left, const operand& right, int32_t place );

	int32_t expressions_precedence ( const translation& t, uint32_t& mark );

	bool expressions_arguments ( translation& t, stock::list < operand >& out );

	operand expressions_bad ( );

	bool expressions_is_bad ( const operand& value );

	void expressions_mark_text ( uint32_t mark, stock::writer& out );

}