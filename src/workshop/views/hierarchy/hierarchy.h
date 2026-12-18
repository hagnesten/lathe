#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "world/world/world.h"
#include "workshop/shell/shell.h"

#define HIERARCHY_INDENT 16.0f

namespace workshop {

	void views_hierarchy ( shell& made );

	void views_hierarchy_drag ( shell& made );

	void views_hierarchy_row ( shell& made, world::entity one, int32_t depth, bool tree );

	stock::text views_entity_name ( const world::world& in, world::entity one );

	stock::text views_entity_title ( const world::world& in, world::entity one );

}