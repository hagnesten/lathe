#pragma once

#include "stock/essentials/integers/integers.h"
#include "gui/nodes/nodes.h"
#include "gui/game/stage/stage.h"

#define LUGGING_FAR 6.0f
#define LUGGING_ASIDE 10.0f

namespace gui {

	void lugging_begin ( stage& on );

	void lugging_end ( stage& on );

	bool lugging_back ( stage& on );

	void lugging_steers ( stage& on, int32_t at );

	bool lugging_steered ( const stage& on, uint64_t id );

	bool lugging_inside ( const stage& on, int32_t at );

	bool lugging_source ( stage& on, const lathe::ui_item& item, const char* key, lathe::ui_result& out );

	bool lugging_target ( stage& on, const char* key, lathe::ui_result& out );

	int32_t lugging_shown ( stage& on, const lathe::ui_item& item, const char* key, lathe::ui_result& out );

}