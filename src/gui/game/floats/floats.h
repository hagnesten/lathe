#pragma once

#include "stock/essentials/integers/integers.h"
#include "gui/nodes/nodes.h"
#include "gui/game/stage/stage.h"

#define FLOATS_TIP_DELAY 0.4
#define FLOATS_GAP 8.0f
#define FLOATS_HOLD 0.5
#define FLOATS_SLIP 12.0f
#define FLOATS_MENU 160.0f
#define FLOATS_BELOW 4.0f

namespace gui {

	int32_t floats_open ( stage& on, const char* key, int32_t index, bool under );

	bool floats_close ( stage& on, int32_t at );

	void floats_place ( stage& on, int32_t at, float x, float y, float width, float height );

	const node* floats_last ( const stage& on );

	int32_t floats_tip ( stage& on, const char* key );

	bool floats_menu_wanted ( stage& on, const node& of );

	int32_t floats_menu ( stage& on, const lathe::ui_item& item, const char* key );

	void floats_menu_close ( stage& on );

	bool floats_menu_begin ( stage& on );

	bool floats_menu_inside ( const stage& on );

	int32_t floats_marker ( stage& on, const lathe::ui_item& item, const char* key, lathe::ui_result& out );

	void floats_end ( stage& on );

}