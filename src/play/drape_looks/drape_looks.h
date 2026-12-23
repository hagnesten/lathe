#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "graphics/meshes/meshes.h"
#include "graphics/sheets/sheets.h"
#include "physics/soft/forms/forms.h"
#include "world/world/world.h"

#define DRAPE_LOOKS_SIDE 0.001f
#define DRAPE_LOOKS_MARK 0.03f
#define DRAPE_LOOKS_LINES_MOST 4096

namespace play {

	void drape_looks_gather ( const world::world& in, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::mesh_item >& out );

	void drape_looks_sheet ( const physics::soft_form& form, const stock::list < stock::vector3 >& points, stock::vector3 from, graphics::mesh_sheet& out );

	bool drape_looks_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out );

	bool drape_looks_box ( const world::world& in, world::entity one, physics::bounds& out );

}