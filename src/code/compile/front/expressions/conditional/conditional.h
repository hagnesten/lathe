#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	operand expressions_conditional ( translation& t );

	operand expressions_chosen ( translation& t, const operand& condition, bool first, int32_t place );

	void expressions_uncertain ( translation& t, int32_t step );

	int32_t expressions_shared_type ( translation& t, const operand& yes, const operand& no, int32_t place );

	int32_t expressions_shared_scalar ( translation& t, const operand& yes, const operand& no );

	int32_t expressions_joined ( translation& t, int32_t a, int32_t b, bool& differs );

	int32_t expressions_shared_pointer ( translation& t, int32_t yes, int32_t no );

	operand expressions_middle ( translation& t, const operand& condition );

	bool expressions_has_place ( const translation& t, const operand& value );

	bool expressions_share_object ( translation& t, const operand& yes, const operand& no, int32_t type );

	int32_t expressions_side ( translation& t, const operand& given, int32_t type, bool object, int32_t place );

}