#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define ORDER_ICON 16.0f
#define ORDER_NAME_WIDTH 200.0f
#define ORDER_SCENE_WIDTH 160.0f
#define ORDER_TRACK_WIDTH 280.0f
#define ORDER_TRACK_LEAST 680.0f
#define ORDER_BAR 8.0f
#define ORDER_BAR_RADIUS 2.0f
#define ORDER_FRESH 500000000ll

namespace workshop {

	void views_order ( shell& made );

	void views_order_read ( shell& made, int64_t now );

	void views_order_direct ( const world::schedule& known, const stock::list < world::order_row >& rows, stock::list < stock::text >& out );

	void views_order_head ( shell& made, bool wide );

	void views_order_phase ( shell& made, int32_t phase, int32_t steps, bool open );

	void views_order_row ( shell& made, int32_t phase, int32_t at, int32_t steps, bool wide, bool started );

	void views_order_track ( shell& made, int32_t step, int32_t steps, gui::tone fill );

	void views_order_wait ( shell& made, const world::order_wait& one, int32_t index );

	stock::text views_order_reason ( const order_sheet& sheet, const world::order_wait& one );

	int32_t views_order_steps ( const stock::list < world::order_row >& rows );

	int32_t views_order_widest ( const order_sheet& sheet );

}