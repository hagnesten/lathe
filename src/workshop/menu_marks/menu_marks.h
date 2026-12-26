#pragma once

#include "stock/essentials/integers/integers.h"
#include "gui/nodes/nodes.h"

#define MENU_MARKS 252

namespace workshop {

	struct menu_mark {

		const char* words = "";
		gui::glyph shape = gui::glyph::BLANK;

	};

	extern const menu_mark menu_marks [ MENU_MARKS ];

	gui::glyph menu_marks_find ( const char* words );

}