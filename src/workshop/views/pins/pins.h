#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"
#include "workshop/views/inspector/inspector.h"

namespace workshop {

	void views_pins ( shell& made, const world::world& in, world::entity one, inspector_keying& keying, stock::text& pending );

	bool views_pins_holds ( const shell& made, const world::type_record& record, const world::field_record& field );

	void views_pins_ask ( shell& made, const world::type_record& record, const world::field_record& field, int32_t row );

	void views_pins_menu ( shell& made );

}