#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "workshop/shell/shell.h"

namespace workshop {

	bool views_cels_key ( shell& made, const world::world& in, world::entity one, const world::field_record& field, stock::text& pending );

}