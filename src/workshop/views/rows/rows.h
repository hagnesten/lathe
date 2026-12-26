#pragma once

#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/shell/shell.h"
#include "world/types/types.h"

#define ROWS_CELL_LEAST 96.0f
#define ROWS_CELL_MOST 260.0f
#define ROWS_KEY_WIDTH 168.0f
#define ROWS_FIND_WIDTH 200.0f
#define ROWS_BAR_WIDE 560.0f
#define ROWS_BEND_WIDTH 320.0f
#define ROWS_ADD_WIDTH 144.0f
#define ROWS_AHEAD 4
#define ROWS_NEW "new"

namespace workshop {

	void views_rows ( shell& made, int32_t bar );

	void views_rows_bar ( shell& made, int32_t bar, const world::type_record* type, stock::text& wanted );

	void views_rows_header ( shell& made, const world::type_record* type, float cell, stock::text& wanted );

	gui::glyph views_rows_glyph ( const content::grid& file, int32_t column, bool curved );

	void views_rows_lines ( shell& made, const world::type_record* type, float cell, stock::text& wanted );

	void views_rows_line ( shell& made, int32_t row, const stock::list < bool >& curved, float cell, stock::text& wanted );

	bool views_rows_curved ( const shell& made, const world::type_record* type, const stock::text& column );

	bool views_rows_curve ( shell& made, const stock::text& words, bool open, int32_t index );

	void views_rows_bend ( shell& made, const world::type_record* type, stock::text& wanted );

	void views_rows_gap ( shell& made, const char* key, float height );

	const world::type_record* views_rows_type ( const shell& made );

	void views_rows_types ( const shell& made, stock::list < stock::text >& paths );

	action_line views_rows_target ( const shell& made, const char* action );

	stock::text views_rows_free ( const shell& made, const stock::text& like );

}