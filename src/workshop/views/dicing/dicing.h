#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/text/text.h"
#include "graphics/canvas/canvas.h"
#include "workshop/shell/shell.h"
#include "workshop/views/cels/cels.h"

#define DICING_VIEW_ROW 32.0f
#define DICING_VIEW_THUMB 26.0f
#define DICING_VIEW_REACH 6.0f
#define DICING_VIEW_HANDLE 6.0f
#define DICING_VIEW_ZOOM 1.2f
#define DICING_VIEW_ZOOM_LEAST 0.05f
#define DICING_VIEW_ZOOM_MOST 64.0f
#define DICING_VIEW_FIT_MOST 16.0f
#define DICING_VIEW_MARGIN 12.0f
#define DICING_VIEW_NUMBER 48.0f
#define DICING_VIEW_NAME 48.0f
#define DICING_VIEW_WAY 104.0f
#define DICING_VIEW_SIDE 148.0f
#define DICING_VIEW_LEFT 1
#define DICING_VIEW_TOP 2
#define DICING_VIEW_RIGHT 4
#define DICING_VIEW_BOTTOM 8

namespace workshop {

	void views_dicing ( shell& made, const cels_shown& shown, stock::text& wanted );

	void views_dicing_switch ( shell& made );

	void views_dicing_list ( shell& made, const cels_shown& shown, stock::text& wanted );

	void views_dicing_line ( shell& made, const cels_shown& shown, int32_t cell, int32_t row, stock::text& wanted );

	void views_dicing_bar ( shell& made, const cels_shown& shown, stock::text& wanted );

	void views_dicing_ways ( shell& made, const cels_shown& shown, stock::text& wanted );

	void views_dicing_numbers ( shell& made );

	void views_dicing_fields ( shell& made, const cels_shown& shown, stock::text& wanted );

	void views_dicing_border ( shell& made, const cels_shown& shown, stock::text& wanted );

	void views_dicing_acts ( shell& made, const cels_shown& shown, stock::text& wanted );

	bool views_dicing_number ( shell& made, const char* key, const char* name, const char* tip, int32_t value, float label, int32_t& typed );

	bool views_dicing_shortcut ( shell& made, const char* chord );

	stock::text views_dicing_named ( const cels_shown& shown, int32_t cell );

	play::cel_cell views_dicing_cell ( const shell& made, const cels_shown& shown, int32_t cell );

	bool views_dicing_measure ( const shell& made, const cels_shown& shown, int32_t& width, int32_t& height );

	bool views_dicing_sheet ( const shell& made, const cels_shown& shown, const cels_box& room, cels_box& out, float& zoom );

	cels_box views_dicing_screen ( const play::cel_cell& cell, const cels_box& sheet, float zoom );

	int32_t views_dicing_sides ( const shell& made, const cels_box& box );

	int32_t views_dicing_under ( const shell& made, const cels_shown& shown, float x, float y );

	void views_dicing_cursor ( shell& made, int32_t sides );

	void views_dicing_sheet_input ( shell& made, const cels_shown& shown, const cels_box& room, stock::text& wanted );

	void views_dicing_zoom ( shell& made, const cels_box& room, float zoom );

	void views_dicing_press ( shell& made, const cels_shown& shown, const cels_box& sheet, float zoom );

	void views_dicing_drag ( shell& made, float x, float y, int32_t width, int32_t height );

	void views_dicing_release ( shell& made, const cels_shown& shown, stock::text& wanted );

	void views_dicing_preview_input ( shell& made, const cels_shown& shown, const cels_box& room, stock::text& wanted );

	stock::vector4 views_dicing_edges ( const shell& made, const cels_shown& shown );

	stock::vector2 views_dicing_pivot ( const shell& made, const cels_shown& shown );

	void views_dicing_sheet_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_dicing_thumb_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_dicing_preview_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

}