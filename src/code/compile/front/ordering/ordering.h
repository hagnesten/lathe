#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	struct function_pattern {

		type_entry shape;
		int32_t pack = -1;

	};

	bool ordering_pattern ( translation& t, int32_t template_index, function_pattern& out );

	int32_t ordering_parameter ( const translation& t, const function_pattern& from, int32_t index );

	bool ordering_leaves ( const translation& t, int32_t template_index, const stock::list < uint8_t >& known );

	bool ordering_takes ( translation& t, int32_t template_index, const function_pattern& wide, const function_pattern& narrow, int32_t count );

	int32_t ordering_functions ( translation& t, int32_t a, int32_t b, int32_t count );

}