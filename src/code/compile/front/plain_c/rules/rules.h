#pragma once

#include "code/compile/front/unit/unit.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/declarations/specifiers/specifiers.h"
#include "code/compile/front/reader/reader.h"

namespace code {

	int32_t c_tag ( translation& t, int32_t name );

	int32_t c_tag_home ( const translation& t );

	bool c_open_parameters ( const translation& t, int32_t function_type );

	bool c_records_agree ( translation& t, int32_t one, int32_t other );

	bool c_enums_agree ( translation& t, int32_t one, int32_t other );

	bool c_pointers_mix ( translation& t, int32_t from, int32_t to, int32_t place );

	bool c_types_agree ( translation& t, int32_t one, int32_t other );

	bool c_functions_agree ( translation& t, int32_t one, int32_t other );

	int32_t c_find_function ( const translation& t, int32_t scope, int32_t name );

	bool c_declare_again ( translation& t, int32_t function_index, const specifiers& given, const declarator& named );

	int32_t c_called ( translation& t, const operand& callee, int32_t given, int32_t place );

	bool c_named_parameters ( translation& t, declarator& out, stock::list < int32_t >& types );

	int64_t c_step ( translation& t, int32_t type );

	bool c_is_null ( const translation& t, const operand& value );

	void c_leave_open ( translation& t, int32_t variable_index, const specifiers& given, const declarator& named );

	void c_close_open ( translation& t );

}