#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "workshop/shell/shell.h"

namespace workshop {

	void views_morphs ( shell& made, const world::world& in, world::entity one, stock::text& pending );

}