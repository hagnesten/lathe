#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "world/world/world.h"
#include "graphics/meshes/meshes.h"
#include "play/drawing/drawing.h"
#include "sdk/lathe/lathe.h"

#define ROPE_LOOKS_ROUGH 0.8f

namespace play {

	void rope_looks_gather ( const world::world& in, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::mesh_item >& out );

	void rope_looks_piece ( stock::vector3 from, stock::vector3 to, float radius, graphics::mesh_item& item );

	void rope_looks_flat ( const world::world& in, const drawing_frame& view, stock::list < lathe::shape >& out );

	bool rope_looks_lines ( const world::world& in, world::entity one, bool flat, stock::list < stock::vector3d >& out );

}