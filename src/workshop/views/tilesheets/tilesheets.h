#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/shell/shell.h"
#include "world/world/world.h"

namespace workshop {

	void views_tilesheets_row ( shell& made, const world::world& in, world::entity one, stock::text& pending );

	void views_tilesheets_places ( shell& made, const world::world& in, world::entity one, stock::text& pending );

	int32_t views_tilesheets_name ( shell& made, const char* key, const char* name, const char* tip );

	bool views_tilesheets_side ( shell& made, const char* key, const char* tip, int32_t& value );

}