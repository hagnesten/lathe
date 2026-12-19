#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define HISTORY_NUMBER_WIDTH 36.0f

namespace workshop {

	void views_history ( shell& made );

	void views_history_row ( shell& made, int32_t step, const char* title, const char* actor, stock::text& wanted );

}