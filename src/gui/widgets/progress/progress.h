#pragma once

#include "stock/essentials/integers/integers.h"
#include "gui/nodes/nodes.h"

#define PROGRESS_WIDTH 160.0f

namespace gui {

	int32_t progress ( context& ui, const char* key, float amount, int32_t index = 0 );

}