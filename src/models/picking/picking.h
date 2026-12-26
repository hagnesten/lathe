#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/model/model.h"

#define PICKING_MESH "mesh"
#define PICKING_MATERIAL "material"
#define PICKING_NAMES_MOST 256

namespace models {

	struct model_pick {

		stock::list < stock::text > meshes;
		stock::list < stock::text > materials;

	};

	bool picking_is ( const stock::text& path );

	bool picking_load ( const stock::text& path, model& out, stock::text& why );

	bool picking_read ( const stock::text& words, model_pick& out, stock::text& why );

	stock::text picking_write ( const stock::text& path, const model_pick& pick );

	void picking_put ( stock::text& into, const char* kind, const stock::text& name );

	stock::text picking_plain ( const stock::text& name );

	const stock::text& picking_node ( const model& of, const model_part& part );

	bool picking_apply ( const model_pick& pick, model& made, stock::text& why );

	bool picking_rests_on ( const stock::text& full, const stock::text& changed );

}