#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define ORDER_STEP_WIDTH 40.0f
#define ORDER_NAME_WIDTH 220.0f
#define ORDER_FRESH 500000000ll

namespace workshop {

	void views_order ( shell& made );

	void views_order_read ( shell& made, int64_t now );

	void views_order_row ( shell& made, const world::order_row& one, bool started );

	void views_order_wait ( shell& made, const world::order_wait& one, int32_t index );

	stock::text views_order_after ( const order_sheet& sheet, const world::order_row& one );

	stock::text views_order_reason ( const order_sheet& sheet, const world::order_wait& one );

	int32_t views_order_widest ( const order_sheet& sheet );

}