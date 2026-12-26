#pragma once

#include "stock/containers/list/list.h"
#include "graphics/meshes/meshes.h"
#include "workshop/shell/shell.h"

namespace workshop {

	bool views_blocking_made ( const world::world& in, world::entity one );

	void views_blocking_lines ( const shell& made, const world::world& in, world::entity chosen, const double* eye, stock::list < graphics::mesh_line >& out );

}