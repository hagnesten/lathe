#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	bool statements_condition ( translation& t, int32_t& value, int32_t& known );

	bool statements_fixed_condition ( translation& t, int32_t& known );

	bool statements_condition_start ( translation& t );

	operand statements_condition_value ( translation& t, bool init, bool tests );

	operand statements_condition_bound ( translation& t, int32_t type, bool tests );

	bool statements_templated ( const translation& t );

	void statements_pass ( translation& t );

	bool statements_entered ( translation& t );

	void statements_unchosen ( translation& t );

	void statements_if ( translation& t );

	void statements_switch ( translation& t );

	bool statements_less ( const translation& t, int32_t type, int64_t a, int64_t b );

	void statements_case ( translation& t );

}