#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define INSPECTOR_NAME_WIDTH 120.0f
#define INSPECTOR_TEXT 0
#define INSPECTOR_CHECK 1
#define INSPECTOR_NUMBERS 2
#define INSPECTOR_PARTS_MOST 16
#define INSPECTOR_STEP 0.01

namespace workshop {

	void views_inspector ( shell& made );

	int32_t views_field_style ( const world::world& in, const world::field_record& field, const stock::text& shown, stock::list < stock::text >& parts, bool& whole );

	void views_inspector_numbers ( shell& made, const char* key, bool color, const stock::list < stock::text >& parts, bool whole, stock::text& pending );

	stock::text views_field_line ( uint64_t id, const char* key, const stock::text& values );

	stock::text views_field_text ( const world::world& in, const world::field_record& field, const uint8_t* at );

}