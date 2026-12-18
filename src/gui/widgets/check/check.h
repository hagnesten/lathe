#pragma once

#include "stock/essentials/integers/integers.h"
#include "gui/nodes/nodes.h"

#define CHECK_SIZE 18.0f

namespace gui {

	bool check ( context& ui, const char* key, bool value, int32_t index = 0 );

	int32_t swatch ( context& ui, const char* key, const float* color, float size, int32_t index = 0 );

}