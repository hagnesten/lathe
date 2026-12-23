#pragma once

#include "workshop/shell/shell.h"

#define TABBING_CLOSE 20.0f
#define TABBING_CROSS 8.0f
#define TABBING_WIDTH 240.0f

namespace workshop {

	bool views_tabbing_close ( shell& made, int32_t view );

	void views_tabbing_pressed ( shell& made, int32_t group, int32_t view, int32_t tab );

	void views_tabbing_more ( shell& made, int32_t group );

	void views_tabbing ( shell& made );

	bool views_tabbing_menu ( shell& made );

	bool views_tabbing_list ( shell& made );

	void views_tabbing_open ( shell& made, int32_t view );

	void views_tabbing_others ( shell& made, int32_t view );

}