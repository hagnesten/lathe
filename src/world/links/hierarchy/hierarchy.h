#pragma once

#include "stock/essentials/integers/integers.h"
#include "world/world/world.h"

namespace world {

	struct parent_link {

		entity of;
		int32_t order = 0;
		int32_t spare = 0;

	};

	entity world_link ( const world& in, entity stored );

	entity hierarchy_parent ( const world& in, entity child );

	int32_t hierarchy_order ( const world& in, entity child );

	bool hierarchy_descends ( const world& in, entity from, entity ancestor );

	bool hierarchy_unlist ( world& in, entity parent, entity child );

	bool hierarchy_list ( world& in, entity parent, entity child, int32_t order );

	void hierarchy_gather ( world& in, const stock::list < entity >& children );

	bool hierarchy_set_parent ( world& in, entity child, entity parent, int32_t order );

	void hierarchy_rest ( world& in, entity root );

	int32_t hierarchy_children ( const world& in, entity parent, const entity*& out );

	bool hierarchy_destroy ( world& in, entity which );

	int32_t hierarchy_destroy_tree ( world& in, entity root );

}