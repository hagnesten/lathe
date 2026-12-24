#pragma once

#include "stock/essentials/integers/integers.h"
#include "gui/nodes/nodes.h"

#define FOLD_ICON 16.0f

namespace gui {

	bool fold ( context& ui, const char* key, const char* title, const char* told, const char* total, bool open, int32_t index = 0 );

}