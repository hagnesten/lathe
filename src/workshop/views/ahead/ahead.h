#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define AHEAD_ICON 16.0f
#define AHEAD_NAME_WIDTH 220.0f
#define AHEAD_NAME_LEAST 80.0f
#define AHEAD_NARROW_REST 72.0f
#define AHEAD_SIZE_WIDTH 72.0f
#define AHEAD_TRACK_WIDTH 240.0f
#define AHEAD_STATE_WIDTH 150.0f
#define AHEAD_TRACK_LEAST 860.0f
#define AHEAD_BAR 8.0f
#define AHEAD_BAR_RADIUS 2.0f
#define AHEAD_BAR_LEAST 0.02f

namespace workshop {

	void views_ahead ( shell& made );

	void views_ahead_bar ( shell& made );

	void views_ahead_head ( shell& made, bool wide, float name );

	void views_ahead_group ( shell& made, int32_t group, bool open );

	void views_ahead_row ( shell& made, const content::held_line& one, const stock::text& root, bool wide, float across, bool started );

	void views_ahead_track ( shell& made, const content::held_line& one );

	void views_ahead_by ( shell& made, const char* name, bool game, int32_t index );

	gui::glyph views_ahead_icon ( int32_t group );

}