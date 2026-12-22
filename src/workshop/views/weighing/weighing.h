#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define WEIGHING_SHOWN 200
#define WEIGHING_NUMBER_WIDTH 80.0f

namespace workshop {

	void views_weighing ( shell& made );

	void views_weighing_bar ( shell& made );

	void views_weighing_steps ( shell& made );

	void views_weighing_choice ( shell& made, const char* name );

	void views_weighing_filled ( shell& made );

	void views_weighing_row ( shell& made, const char* key, const stock::text& name, const stock::text& size, const stock::text& change, gui::tone ink, int32_t index );

	void views_weighing_files ( shell& made );

}