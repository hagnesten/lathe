#pragma once

#include "stock/containers/list/list.h"
#include "graphics/meshes/meshes.h"
#include "world/world/world.h"

#define PLUGGING_VIEW_HALF 0.12f
#define PLUGGING_VIEW_ARROW 0.45f
#define PLUGGING_VIEW_HEAD 0.1f

namespace workshop {

	void views_plugging_lines ( const world::world& in, const double* eye, stock::list < graphics::mesh_line >& out );

}