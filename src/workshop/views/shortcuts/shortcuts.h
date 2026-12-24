#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define SHORTCUTS_KEYS_WIDTH 176.0f
#define SHORTCUTS_TITLE_WIDTH 240.0f
#define SHORTCUTS_WIDE 720.0f

namespace workshop {

	void views_shortcuts ( shell& made );

	void views_shortcuts_menu ( shell& made, const stock::text& menu, int32_t index, const stock::text& filter, const action_definition* picked, bool wide, stock::text& pending );

	void views_shortcuts_row ( shell& made, int32_t index, bool picked, bool wide, stock::text& pending );

}