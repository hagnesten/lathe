#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	bool covariant_place ( translation& t, int32_t function_index, stock::list < int32_t >& slots );

	int32_t covariant_entry ( translation& t, int32_t function_index, int32_t overridden );

	int32_t covariant_called ( const translation& t, int32_t entry );

	int32_t covariant_result ( translation& t, int32_t result, int32_t function_index, int32_t entry );

}