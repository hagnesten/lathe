#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	struct bound_names {

		stock::list < int32_t > names;
		stock::list < int32_t > places;

	};

	void statements_structured ( translation& t, int32_t type, const operand* given, int32_t place );

	bool statements_binds_next ( translation& t, int32_t type );

	bool statements_bound_value ( translation& t, int32_t type, const operand* given, int32_t place, bound_names& names, operand& whole );

	bool statements_bound_names ( translation& t, bound_names& out );

	bool statements_bound_whole ( translation& t, const operand& value, uint8_t qualifiers, type_kind by, int32_t place, operand& out );

	void statements_bind_all ( translation& t, const bound_names& given, const operand& whole, int32_t place );

	bool statements_bind_part ( translation& t, const bound_names& given, int32_t index, const operand& part, int32_t declared );

	void statements_bind_fields ( translation& t, const bound_names& given, const operand& whole, int32_t record_index, int32_t place );

	int32_t statements_std_class ( translation& t, const char* name, const template_argument* arguments, int32_t count, int32_t place );

	int32_t statements_tuple_size ( translation& t, int32_t type, int32_t place );

	int32_t statements_tuple_element ( translation& t, int32_t type, const template_argument& index, int32_t place );

	void statements_bind_tuple ( translation& t, const bound_names& given, const operand& whole, int32_t place );

}