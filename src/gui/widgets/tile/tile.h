#pragma once

#include "stock/essentials/integers/integers.h"
#include "gui/nodes/nodes.h"

#define TILE_NONE 0
#define TILE_PICKED 1
#define TILE_OPENED 2
#define TILE_ICON 44.0f
#define TILE_LETTERS_LEAST 1

namespace gui {

	int32_t tile ( context& ui, const char* key, const char* words, glyph shape, bool selected, int32_t index = 0, const char* shown = nullptr, float side = TILE_ICON );

	stock::text tile_line ( const context& ui, const stock::text& words, float room );

	int32_t tile_icon ( const context& ui, int32_t at );

}