#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

namespace workshop {

	bool views_importing ( shell& made );

	void views_importing_head ( shell& made );

	void views_importing_rows ( shell& made, stock::text& wanted );

	void views_importing_presets ( shell& made, stock::text& wanted );

	stock::text views_importing_place ( const shell& made );

}