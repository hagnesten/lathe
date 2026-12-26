#pragma once

#include "code/compile/front/supplied/supplied.h"
#include "code/compile/front/unit/unit.h"

namespace code {

	operand expressions_sizeof ( translation& t );

	operand expressions_fast_fail ( translation& t, int32_t place );

	operand expressions_supplied ( translation& t, const supplied_function& called );

	operand expressions_supplied_body ( translation& t, const supplied_function& called, int32_t place );

	operand expressions_offset_of ( translation& t, int32_t place );

	operand expressions_bits ( translation& t, const supplied_function& called, int32_t place );

	operand expressions_same_bits ( translation& t, int32_t place );

	operand expressions_not_a_number ( translation& t, const supplied_function& called );

	operand expressions_same_pointer ( translation& t, int32_t place );

	operand expressions_assumed ( translation& t );

	operand expressions_ignored ( translation& t );

	operand expressions_prefetched ( translation& t );

	operand expressions_type_class ( translation& t );

	operand expressions_aligned ( translation& t, int32_t place );

}