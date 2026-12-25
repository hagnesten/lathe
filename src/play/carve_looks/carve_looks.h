#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/shared/shared.h"
#include "stock/math/positions/positions.h"
#include "stock/threading/atomic/atomic.h"
#include "graphics/meshes/meshes.h"
#include "graphics/sheets/sheets.h"
#include "play/carving/carving.h"
#include "sim/voxels/matter/matter.h"
#include "sim/voxels/skinning/skinning.h"
#include "world/world/world.h"

#define CARVE_LOOKS_MOST 128

namespace play {

	struct carve_range {

		uint32_t kind = 0;
		int32_t first = 0;
		int32_t count = 0;

	};

	struct carve_part {

		uint64_t key = 0;
		sim::chunk_place group;
		stock::shared < graphics::mesh_sheet > sheet;
		stock::list < carve_range > ranges;

	};

	struct carve_shade {

		float color [ 4 ] = { };
		uint16_t glow [ 3 ] = { };
		uint16_t rough = 0;
		uint16_t metal = 0;
		uint16_t spare [ 3 ] = { };

	};

	struct carve_look {

		uint64_t key = 0;
		stock::list < carve_part > parts;

	};

	struct carve_looks_shelf {

		stock::list < carve_look > looks;

	};

	struct carve_looks_hold {

		carve_looks_shelf* open = nullptr;
		stock::spin guard;

	};

	extern carve_looks_hold carve_looks_now;

	void carve_looks_close ( );

	void carve_looks_gather ( const world::world& in, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::mesh_item >& out );

	bool carve_looks_find ( const world::world& in, world::entity one, const carving_volume& of, carve_look& out );

	void carve_looks_reuse ( carve_part& into );

	void carve_looks_make ( const carving_volume& of, carve_part& into );

	void carve_looks_kind ( const sim::matter_kit& kit, uint32_t kind, graphics::mesh_item& out );

	void carve_looks_shades ( const sim::matter_kit& kit, stock::list < carve_shade >& out );

	bool carve_looks_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out );

}