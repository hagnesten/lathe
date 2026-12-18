#pragma once

#include "stock/essentials/integers/integers.h"
#include "gui/nodes/nodes.h"

#define ICON_LINE 1.5f

namespace gui {

	int32_t icon ( context& ui, const char* key, glyph shape, float size, tone ink, int32_t index = 0 );

}