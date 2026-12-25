#pragma once

#include "stock/essentials/integers/integers.h"
#include "gui/nodes/nodes.h"
#include "workshop/docking/docking.h"

namespace workshop {

	struct shell;

	enum class view_home : int32_t {

		MIDDLE,
		BELOW,
		LEFT,
		RIGHT

	};

	struct view_row {

		dock_view view = dock_view::HIERARCHY;
		const char* key = "";
		const char* title = "";
		const char* menu = "";
		gui::glyph shape = gui::glyph::BLANK;
		view_home home = view_home::MIDDLE;
		void ( *draw ) ( shell& made ) = nullptr;

	};

	extern const view_row viewing_rows [ DOCK_VIEWS ];

	const view_row* viewing_row ( int32_t view );

}