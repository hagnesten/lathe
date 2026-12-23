#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "workshop/shell/shell.h"

namespace workshop {

	struct value_row {

		stock::text name;
		float value = 0.0f;
		bool own = false;
		bool trigger = false;
		int32_t index = 0;
		const char* action = "";
		const char* reset = "";
		stock::text field;
		bool keyed = false;
		stock::text brush;
		bool brushing = false;
		stock::text drop;

	};

	void views_parameters ( shell& made, const world::world& in, world::entity one, stock::text& pending );

	void views_parameters_title ( shell& made, const char* words );

	void views_parameters_row ( shell& made, const value_row& shown, stock::text& pending );

}