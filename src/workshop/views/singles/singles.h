#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/shell/shell.h"
#include "world/types/types.h"

namespace workshop {

	bool views_singles ( shell& made );

	void views_singles_head ( shell& made, const world::type_record& record );

	void views_singles_field ( shell& made, const world::world& in, int32_t type, const world::field_record& field, const uint8_t* cell, stock::text& pending );

	void views_singles_label ( shell& made, const world::field_record& field, const uint8_t* cell, const stock::text& key, stock::text& pending );

}