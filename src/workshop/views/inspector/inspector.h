#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define INSPECTOR_NAME_WIDTH 120.0f

namespace workshop {

	void views_inspector ( shell& made );

	stock::text views_field_text ( const world::world& in, const world::field_record& field, const uint8_t* at );

}