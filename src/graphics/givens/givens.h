#pragma once

#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/names/names.h"
#include "models/materials/materials.h"

namespace graphics {

	struct mesh_drawer;

	struct mesh_item;

	struct material_slot;

	struct given_look {

		stock::name path;
		uint64_t key = 0;
		uint64_t used = 0;

	};

	uint64_t givens_key ( const mesh_item& item );

	bool givens_link ( const material_slot& from, const mesh_item& item, models::material& into, stock::text& why );

	bool givens_fits ( const material_slot& slot, const mesh_item& item );

	void givens_begin ( mesh_drawer& drawer );

	void givens_take ( mesh_drawer& drawer, mesh_item& item );

	void givens_forget ( mesh_drawer& drawer );

}