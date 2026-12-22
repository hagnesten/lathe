#pragma once

#include "code/compile/middle/evaluate/evaluate.h"

#define LIBRARY_COUNT 19
#define LIBRARY_WIDE 0

namespace code {

	enum class library_kind : uint8_t {

		LENGTH,
		COMPARE,
		FIND,
		COPY,
		FILL,
		FLOOR,
		CEIL,
		TRUNC,
		ROUND,
		COPY_SIGN

	};

	struct library_function {

		const char* name = "";
		library_kind kind = library_kind::LENGTH;
		int32_t width = 1;

	};

	extern const library_function library_functions [ LIBRARY_COUNT ];

	bool library_call ( evaluate_state& s, int32_t symbol, const evaluate_value* given, evaluate_value& result );

	bool library_memory ( evaluate_state& s, library_kind kind, int32_t width, const evaluate_value* given, evaluate_value& result );

	bool library_letter ( evaluate_state& s, const evaluate_value& from, int64_t index, int32_t width, int64_t& letter );

	int64_t library_narrow ( int64_t value, int32_t width );

	double library_real ( library_kind kind, double value, double sign );

}