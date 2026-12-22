#pragma once

#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/overloads/overloads.h"

#define LISTS_NAME "initializer_list"

namespace code {

	int32_t lists_element ( translation& t, int32_t type );

	int32_t lists_taken ( translation& t, int32_t function_index );

	bool lists_values ( translation& t, const operand& given, stock::list < operand >& out );

	int32_t lists_decayed ( translation& t, const operand& value );

	int32_t lists_choose ( translation& t, int32_t symbol, const operand& given );

	int32_t lists_choose_constructor ( translation& t, int32_t type, const operand& given );

	int32_t lists_choose_operator ( translation& t, uint32_t mark, int32_t type );

	bool lists_deduce ( translation& t, int32_t pattern, const operand& given, stock::list < template_argument >& bound, stock::list < uint8_t >& known );

	int32_t lists_auto ( translation& t, int32_t type );

	int32_t lists_of ( translation& t, int32_t place );

	bool lists_constants ( translation& t, const stock::list < operand >& values, int32_t element, stock::list < uint8_t >& bytes );

	init_place lists_storage ( translation& t, const init_place& at, int32_t array, bool& local, int32_t place );

	void lists_point ( translation& t, const init_place& at, int32_t type, const init_place& backing, int64_t count );

	bool lists_build ( translation& t, const init_place& at, int32_t type, int32_t place );

	operand lists_operand ( translation& t, int32_t type, bool keeps, int32_t place );

	bool lists_arguments ( translation& t, int32_t type, stock::list < operand >& out );

}