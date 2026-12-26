#pragma once

#include "stock/essentials/integers/integers.h"
#include "gui/nodes/nodes.h"
#include "gui/game/stage/stage.h"

namespace gui {

	int32_t lengthy_begin ( stage& on, const lathe::ui_item& item, const char* key, lathe::ui_result& out );

	void lengthy_close ( stage& on );

	void lengthy_reveal ( context& ui, uint64_t id );

}