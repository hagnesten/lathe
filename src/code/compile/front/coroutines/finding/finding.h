#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	int32_t coroutines_past_class ( const translation& t, int32_t at );

	int32_t coroutines_past_lambda ( const translation& t, int32_t at );

	int32_t coroutines_written ( const translation& t, int32_t function_index );

	bool coroutines_inside ( const translation& t );

}