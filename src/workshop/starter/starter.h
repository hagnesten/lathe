#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gui/nodes/nodes.h"

namespace workshop {

	struct starter_kit {

		const char* key = nullptr;
		const char* title = nullptr;
		const char* about = nullptr;
		gui::glyph mark = gui::glyph::GAME;
		uint64_t members = 0;
		uint64_t player = 0;
		const char* scene = nullptr;
		const char* actions = nullptr;
		const char* parts = nullptr;
		const char* header = nullptr;
		const char* rules = nullptr;

	};

	bool starter_make ( const stock::text& folder, const stock::text& name, stock::text& project, stock::text& why, const starter_kit* kit = nullptr );

	bool starter_write ( const stock::text& path, const char* letters, stock::text& why );

	bool starter_folder ( const stock::text& path, stock::text& why );

	bool starter_default_folder ( stock::text& out );

}