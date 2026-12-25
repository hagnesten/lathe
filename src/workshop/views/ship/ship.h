#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define SHIP_NAME_WIDTH 104.0f
#define SHIP_SIZE_WIDTH 100.0f
#define SHIP_PROBLEMS_SHOWN 8
#define SHIP_ICON 16.0f

namespace workshop {

	enum class ship_group : int32_t { GAME, SHIP, LAST, STEPS, FILES };

	void views_ship ( shell& made );

	bool views_ship_fold ( shell& made, ship_group which, const char* title, const char* told, const stock::text& total );

	int32_t views_ship_row ( shell& made, const char* key, int32_t index );

	void views_ship_field ( shell& made, const char* name, stock::text& value, const char* hint, const char* note, ship_browse browse );

	void views_ship_parts ( shell& made );

	void views_ship_host ( shell& made, stock::text& wanted );

	void views_ship_part ( shell& made, const content::game_part& part, int32_t index, stock::text& wanted );

	void views_ship_line ( shell& made, const char* name, const char* value, gui::tone ink, bool path, int32_t index );

	void views_ship_report ( shell& made );

}