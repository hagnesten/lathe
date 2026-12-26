#pragma once

#include "code/compile/front/supplied/supplied.h"
#include "code/compile/front/unit/unit.h"

namespace code {

	operand reals ( translation& t, const supplied_function& called, int32_t place );

	int32_t reals_given ( translation& t, int32_t count, int32_t place, int32_t ( & values ) [ 2 ] );

	int32_t reals_constant ( translation& t, ir_type width, double value );

	int32_t reals_least ( translation& t, ir_type width );

	int32_t reals_size ( translation& t, ir_type width, int32_t value );

	int32_t reals_sign ( translation& t, ir_type width, int32_t value );

	int32_t reals_test ( translation& t, supplied_kind kind, ir_type width, int32_t value );

	int32_t reals_order ( translation& t, ir_op op, int32_t left, int32_t right );

	operand reals_class ( translation& t, int32_t place );

}