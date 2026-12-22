#pragma once

#include "code/compile/front/unit/unit.h"
#include "code/compile/front/initialize/initialize.h"

namespace code {

	void statements_body ( translation& t );

	void statements_function ( translation& t, int32_t function_index );

	int32_t statements_begin ( translation& t, int32_t function_index, int32_t outer );

	void statements_end ( translation& t );

	void statements_run_off ( translation& t, ir_function& made );

	void statements_lambda ( translation& t, int32_t function_index, int32_t capture_default );

}