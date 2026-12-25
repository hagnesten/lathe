#pragma once

#include "gui/game/stage/stage.h"
#include "input/remapping/remapping.h"

#define CONTROLS_WIDTH 190.0f
#define CONTROLS_NAME_WIDTH 200.0f
#define CONTROLS_WAY_WIDTH 130.0f

namespace gui {

	void controls_begin ( stage& on );

	void controls_end ( stage& on );

	void controls_reset ( stage& on, const char* action );

	int32_t controls_make ( stage& on, const lathe::ui_item& item, const char* action, bool& clicked, lathe::ui_result& out );

	input::remap_slot controls_slot ( const stage& on, const char* action, bool pad, int32_t index );

	void controls_click ( stage& on, const lathe::ui_item& item, const char* action );

	bool controls_here ( const input::remap_slot& a, const input::remap_slot& b );

	stock::text controls_shown ( stage& on, const input::remap_slot& slot, const char* asked );

	stock::text controls_name ( stage& on, int32_t action );

	const char* controls_say ( stage& on, const char* key, const char* plain, const char* first = nullptr, const char* second = nullptr );

	bool controls_list ( stage& on, const lathe::ui_item& item );

	void controls_row ( stage& on, const input::remap_row& row, int32_t index );

	bool controls_ways ( const stage& on );

	void controls_way ( stage& on, int32_t action );

	void controls_cell ( stage& on, const input::remap_slot& slot );

	void controls_question ( stage& on );

	void controls_label ( stage& on, const char* words, const char* key, float width );

	bool controls_button ( stage& on, const char* words, const char* key );

}