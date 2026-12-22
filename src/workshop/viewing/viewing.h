#pragma once

#include "stock/essentials/integers/integers.h"
#include "gui/nodes/nodes.h"
#include "workshop/docking/docking.h"

namespace workshop {

	struct shell;

	struct view_row {

		dock_view view = dock_view::HIERARCHY;
		const char* key = "";
		const char* title = "";
		gui::glyph shape = gui::glyph::BLANK;
		void ( *draw ) ( shell& made ) = nullptr;

	};

	extern const view_row viewing_rows [ DOCK_VIEWS ];

	const view_row* viewing_row ( int32_t view );

}