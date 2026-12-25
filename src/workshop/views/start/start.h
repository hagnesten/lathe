#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"
#include "workshop/starter/starter.h"

#define START_SIDE_WIDTH 420.0f
#define START_ICON 20.0f
#define START_BIG_ICON 24.0f
#define START_DATE_WIDTH 96.0f
#define START_LINE_GAP 2.0f
#define START_CHECK 14.0f
#define START_KIT_HEIGHT 54.0f
#define START_KITS_LEAST 108.0f
#define START_ABOVE_KITS 240.0f
#define START_BELOW_KITS 160.0f

namespace workshop {

	void views_start ( shell& made );

	void views_start_recent ( shell& made );

	void views_start_row ( shell& made, const hub_entry& one, int32_t group, stock::text& wanted );

	bool views_start_action ( shell& made, const char* key, gui::glyph shape, const char* title, const char* note );

	bool views_start_kit ( shell& made, const starter_kit& kit, bool picked );

	void views_start_enter ( shell& made );

	void views_start_side ( shell& made );

	void views_start_kits ( shell& made );

	void views_start_new ( shell& made );

}