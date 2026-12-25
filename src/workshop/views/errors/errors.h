#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define ERRORS_SEARCH_WIDTH 260.0f
#define ERRORS_FILE_WIDTH 200.0f
#define ERRORS_LINE_WIDTH 56.0f
#define ERRORS_ICON 16.0f
#define ERRORS_NARROW 720.0f

namespace workshop {

	void views_errors ( shell& made );

	void views_errors_toggle ( shell& made, int32_t level, int32_t count, const char* one, const char* many );

	bool views_errors_analyze ( shell& made, bool narrow );

	bool views_errors_shows ( const shell& made, const code::problem& one, const stock::text& filter );

	gui::glyph views_errors_glyph ( code::problem_level level );

	gui::tone views_errors_tone ( code::problem_level level );

	stock::text views_errors_open_line ( const code::problem& one );

}