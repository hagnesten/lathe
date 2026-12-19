#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gui/nodes/nodes.h"

#define NUMBER_NONE 0
#define NUMBER_DRAGGING 1
#define NUMBER_DONE 2
#define NUMBER_WRONG 3
#define NUMBER_DRAG_START 3.0f

namespace gui {

	int32_t number ( context& ui, const char* key, const char* shown, double value, double step, double& out, int32_t index = 0 );

	bool number_read ( const stock::text& words, double& out );

	bool number_reckon ( const stock::text& words, double current, double& out );

}