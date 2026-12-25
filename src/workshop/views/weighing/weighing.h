#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/shell/shell.h"

#define WEIGHING_SHOWN 200
#define WEIGHING_NUMBER_WIDTH 80.0f
#define WEIGHING_TRACK_WIDTH 220.0f
#define WEIGHING_TRACK_LEAST 640.0f
#define WEIGHING_BAR 8.0f
#define WEIGHING_BAR_RADIUS 3.0f
#define WEIGHING_BAR_LEAST 0.01f

namespace workshop {

	struct weighing_line {

		const char* key = "";
		int32_t index = 0;
		gui::glyph kind = gui::glyph::FILE;
		stock::text name;
		stock::text size;
		stock::text change;
		float share = 0.0f;
		gui::tone fill = gui::tone::ACCENT;
		gui::tone ink = gui::tone::TEXT_DIM;

	};

	void views_weighing ( shell& made );

	void views_weighing_bar ( shell& made, bool wide );

	void views_weighing_named ( shell& made, const char* name, bool wide );

	void views_weighing_steps ( shell& made, bool wide );

	gui::glyph views_weighing_glyph ( const stock::text& step );

	void views_weighing_head ( shell& made, const char* key, const char* name, const char* size, const char* change, bool wide );

	int32_t views_weighing_row ( shell& made, const weighing_line& line, bool wide );

	void views_weighing_track ( shell& made, float share, gui::tone fill );

	void views_weighing_files ( shell& made, bool wide );

}