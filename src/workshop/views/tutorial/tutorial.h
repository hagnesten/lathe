#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define TUTORIAL_TEXT_MOST 600.0f

namespace workshop {

	void views_tutorial ( shell& made );

	void views_tutorial_choices ( shell& made, stock::text& wanted );

}