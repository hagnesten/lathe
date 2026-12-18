#pragma once

#include "stock/essentials/integers/integers.h"
#include "gui/nodes/nodes.h"

#define GRIP_LINE 2.0f

namespace gui {

	bool grip ( context& ui, const char* key, bool across, int32_t index = 0 );

}