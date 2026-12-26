#pragma once

#include "code/compile/front/unit/unit.h"
#include "code/compile/front/qualify/qualify.h"

#define ACCESS_MOST_ARROWS 64

namespace code {

	operand expressions_member ( translation& t, const operand& object, bool arrow, int32_t place );

	operand expressions_through ( translation& t, const operand& object, int32_t named, int32_t owner );

	bool expressions_names_class ( const translation& t );

	bool expressions_qualified_member ( translation& t, int32_t record_index, resolved& out );

	operand expressions_named_destructor ( translation& t, const operand& base, int32_t record_index, int32_t owner, int32_t place );

	operand expressions_scalar_destructor ( translation& t, int32_t type, int32_t place );

	operand expressions_field ( translation& t, const operand& object, int32_t field_index, int32_t place );

	operand expressions_subscript ( translation& t, const operand& base, stock::list < operand >& values, int32_t place );

	operand expressions_index ( translation& t, const operand& base, const operand& index, int32_t place );

	operand expressions_settled ( translation& t, const operand& given );

	operand expressions_dereference ( translation& t, const operand& pointer, int32_t place );

	operand expressions_address_of ( translation& t, const operand& target, int32_t place );

	operand expressions_overloaded ( translation& t, uint32_t mark, const operand* operands, int32_t count, int32_t place, bool& found );

}