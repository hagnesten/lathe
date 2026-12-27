#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/arranging/arranging.h"
#include "workshop/browsing/browsing.h"
#include "workshop/shell/shell.h"

#define PREFERRING_FILE "appearance.lines"

namespace program {

	struct preference_values {

		int32_t theme = ARRANGING_THEME_SYSTEM;
		bool stats = false;
		int32_t frame_cap = PACING_SCREEN;
		bool check_off = false;
		int32_t hdr = 0;
		int32_t code_editor = 0;
		int32_t tile_size = BROWSING_TILES_USUAL;
		stock::text columns;
		stock::text language;
		workshop::code_look code_paint;
		gui::theme_paint editor_paint;

		bool operator== ( const preference_values& other ) const;

	};

	bool preferring_file ( stock::text& out );

	void preferring_read ( const stock::text& path, preference_values& out );

	bool preferring_keep ( const stock::text& path, const preference_values& values );

	preference_values preferring_of ( const workshop::shell& made );

}