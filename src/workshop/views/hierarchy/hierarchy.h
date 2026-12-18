#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "world/world/world.h"
#include "workshop/shell/shell.h"
#include "workshop/naming/naming.h"

namespace workshop {

	void views_hierarchy ( shell& made );

	gui::glyph views_hierarchy_glyph ( const world::world& in, world::entity one );

	void views_hierarchy_drag ( shell& made );

	void views_hierarchy_row ( shell& made, world::entity one, int32_t depth, bool tree );

}