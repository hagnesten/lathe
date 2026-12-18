#pragma once

#include "stock/essentials/integers/integers.h"
#include "gui/nodes/nodes.h"

#define TREE_INDENT 14.0f
#define TREE_FOLD 16.0f
#define TREE_ROW 22.0f
#define TREE_NONE 0
#define TREE_PICKED 1
#define TREE_FOLDED 2
#define TREE_LEAF -1
#define TREE_CLOSED 0
#define TREE_OPEN 1

namespace gui {

	int32_t tree_row ( context& ui, const char* words, glyph shape, int32_t depth, int32_t fold, bool selected, int32_t index = 0 );

	float tree_lead ( int32_t depth );

}