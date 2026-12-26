#pragma once

#include "stock/essentials/integers/integers.h"
#include "gui/nodes/nodes.h"

#define ICON_LINE 1.5f
#define ICON_SIZE 16.0f
#define ICON_GAP 6.0f
#define ICON_GLYPHS 203
#define ICON_ROWS 50

namespace gui {

	struct icon_row {

		glyph shape = glyph::BLANK;
		uint32_t code = 0;

	};

	extern const icon_row icon_rows [ ICON_ROWS ];

	int32_t icon ( context& ui, const char* key, glyph shape, float size, tone ink, int32_t index = 0 );

	int32_t picture ( context& ui, const char* key, const char* path, float size, tone ink, int32_t index = 0 );

	void with_icon ( context& ui, int32_t at, glyph shape, tone ink = tone::NONE );

	void with_flag ( context& ui, int32_t at, const char* code );

	void flat ( context& ui, int32_t at );

	void icon_only ( context& ui, int32_t at );

	uint32_t icon_code ( glyph shape );

}