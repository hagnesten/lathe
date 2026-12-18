#pragma once

#include "stock/essentials/integers/integers.h"
#include "gui/nodes/nodes.h"

#define TAB_MARK 2.0f

namespace gui {

	bool tab ( context& ui, const char* key, const char* words, bool shown, bool marked, int32_t index = 0 );

}