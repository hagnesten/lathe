#pragma once

#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "workshop/shell/shell.h"

#define LEFTOVERS_SECTION "values without code"

namespace workshop {

	void views_leftovers ( shell& made, const world::world& in, world::entity one, stock::text& pending );

}