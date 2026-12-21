#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	bool statements_condition ( translation& t, int32_t& value, int32_t& known );

	operand statements_condition_value ( translation& t, bool init );

	void statements_if ( translation& t );

	void statements_switch ( translation& t );

	void statements_case ( translation& t );

}