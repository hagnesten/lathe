#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	bool narrowing_fits_integer ( const translation& t, const operand& value, int32_t to );

	bool narrowing_fits_always ( const translation& t, const operand& value, int32_t to );

	bool narrowing_loses ( const translation& t, const operand& value, int32_t to );

	bool narrowing_known ( translation& t, int32_t start, operand& value );

	operand narrowing_checked ( translation& t, const operand& given, int32_t to, bool direct, int32_t start );

}