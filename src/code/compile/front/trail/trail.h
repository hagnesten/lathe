#pragma once

#include "code/compile/front/unit/unit.h"

#define TRAIL_MOST_NOTES 6

namespace code {

	void trail_enter ( translation& t, int32_t record_index, int32_t template_index, int32_t place );

	void trail_leave ( translation& t );

	void trail_write_functions ( translation& t, int32_t function_index, int32_t& left );

	void trail_write ( translation& t );

}