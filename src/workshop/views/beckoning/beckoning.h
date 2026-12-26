#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define BECKONING_WIDTH 480.0f
#define BECKONING_TOP 0.28f

namespace workshop {

	void views_beckoning ( shell& made );

	void views_beckoning_file ( shell& made, const stock::text& path );

	void views_beckoning_arrive ( shell& made );

}