#pragma once

#include "stock/essentials/integers/integers.h"
#include "gui/nodes/nodes.h"

namespace gui {

	int32_t label ( context& ui, const char* words, tone ink = tone::TEXT, int32_t index = 0 );

	void keep_end ( context& ui, int32_t at );

	void keep_start ( context& ui, int32_t at );

}