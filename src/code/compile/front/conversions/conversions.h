#pragma once

#include "code/compile/front/overloads/overloads.h"
#include "code/compile/front/unit/unit.h"

#define CONVERSIONS_NONE -1

namespace code {

	enum class conversion_result : uint8_t {

		VALUE,
		LVALUE,
		TEMPORARY

	};

	struct conversion_search {

		int32_t target = 0;
		conversion_result wanted = conversion_result::VALUE;
		bool allow_explicit = false;
		int32_t best = CONVERSIONS_NONE;
		argument_fit object;
		int32_t rank = 0;
		bool tied = false;

	};

	int32_t conversions_rank ( translation& t, const conversion_search& search, int32_t function_index );

	void conversions_consider ( translation& t, const operand& given, int32_t record_index, conversion_search& search );

	bool conversions_rival ( const translation& t, const conversion_search& search, int32_t function_index );

	conversion_search conversions_look ( translation& t, const operand& given, int32_t type, conversion_result wanted, bool allow_explicit );

	bool conversions_settle ( translation& t, const operand& given, int32_t type, bool allow_explicit, int32_t place );

	int32_t conversions_find ( translation& t, const operand& given, int32_t type, conversion_result wanted, bool allow_explicit );

	int32_t conversions_find_reference ( translation& t, const operand& given, int32_t reference );

	int32_t conversions_called ( const translation& t, int32_t record_index, int32_t count );

	operand conversions_call ( translation& t, const operand& given, int32_t function_index, int32_t place );

	operand conversions_counted ( translation& t, const operand& given, int32_t place );

	operand conversions_refer ( translation& t, const operand& given, int32_t reference, int32_t place );

}