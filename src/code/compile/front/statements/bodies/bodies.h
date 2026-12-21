#pragma once

#include "code/compile/front/unit/unit.h"
#include "code/compile/front/initialize/initialize.h"

namespace code {

	void statements_function ( translation& t, int32_t function_index );

	void statements_base_part ( translation& t, const init_place& inner, int32_t base, const stock::list < int32_t >& names, const stock::list < int32_t >& starts, const stock::list < int32_t >& places, int32_t place );

	void statements_construct ( translation& t, int32_t function_index );

	int32_t statements_begin ( translation& t, int32_t function_index, int32_t outer );

	void statements_end ( translation& t );

	void statements_lambda ( translation& t, int32_t function_index, int32_t record_index, stock::list < int32_t >& captures, int32_t capture_default );

}