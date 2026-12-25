#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "workshop/shell/shell.h"
#include "play/telling/telling.h"

#define LOG_ICON 16.0f
#define LOG_TICK_WIDTH 72.0f
#define LOG_TICK_NARROW 48.0f
#define LOG_SYSTEM_WIDTH 200.0f
#define LOG_SIDE_WIDTH 120.0f
#define LOG_SIDE_NARROW 88.0f
#define LOG_NARROW 520.0f

namespace workshop {

	void views_log ( shell& made );

	void views_log_bar ( shell& made, const stock::list < play::telling_line >& lines, const stock::list < stock::text >& sides, bool narrow, stock::text& filter );

	void views_log_toggle ( shell& made, int32_t level, int32_t count, bool narrow );

	void views_log_row ( shell& made, const play::telling_line& one, bool narrow, stock::text& opening );

	gui::glyph views_log_glyph ( lathe::report_level level );

	gui::tone views_log_tone ( lathe::report_level level );

}