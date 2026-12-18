#pragma once

#include "stock/essentials/integers/integers.h"
#include "gui/nodes/nodes.h"

#define SLIDER_WIDTH 160.0f
#define SLIDER_THUMB 8.0f
#define SLIDER_TRACK 4.0f

namespace gui {

	bool slider ( context& ui, const char* key, double value, double least, double most, double& out, int32_t index = 0 );

}