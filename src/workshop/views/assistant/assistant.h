#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define ASSISTANT_LABEL_WIDTH 80.0f
#define ASSISTANT_TEXT_MOST 640.0f

namespace workshop {

	void views_assistant ( shell& made );

	void views_assistant_lines ( shell& made );

	void views_assistant_request ( shell& made, stock::text& wanted );

}