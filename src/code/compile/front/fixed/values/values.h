#pragma once

#include "code/compile/front/constants/constants.h"

namespace code {

	bool fixed_values_scalar ( const translation& t, int32_t type );

	int32_t fixed_values_keep ( translation& t, fixed_value& made );

	int32_t fixed_values_hold ( translation& t, const operand& given );

	operand fixed_values_live ( translation& t, const operand& given );

	int32_t fixed_values_symbol ( translation& t, int32_t index );

	operand fixed_values_operand ( translation& t, int32_t index, int32_t place );

	operand fixed_values_scalar_operand ( translation& t, const fixed_value& value, int32_t place );

	bool fixed_values_finish ( translation& t, const constant_trial& trial, int32_t type, fixed_value& out );

	bool fixed_values_address ( translation& t, int32_t start, operand& out );

	bool fixed_values_evaluate ( translation& t, int32_t start, int32_t type, fixed_value& out );

	bool fixed_values_refuse ( translation& t, int32_t place );

	bool fixed_values_read ( translation& t, template_argument& out );

	int32_t fixed_values_type ( translation& t, int32_t wanted, operand& given, int32_t place );

	bool fixed_values_allowed ( translation& t, int32_t type, const operand& given, int32_t place );

	bool fixed_values_convert ( translation& t, int32_t type, const operand& given, int32_t place, fixed_value& out );

	bool fixed_values_settle ( translation& t, int32_t wanted, template_argument& value, int32_t place );

	bool fixed_values_internal ( const translation& t, int32_t index );

}