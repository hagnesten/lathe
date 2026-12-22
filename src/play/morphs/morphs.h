#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "sdk/lathe/lathe.h"
#include "world/world/world.h"
#include "graphics/meshes/meshes.h"
#include "animation/skeletal/skeletons/skeletons.h"
#include "animation/skeletal/shelf/shelf.h"

namespace play {

	void morphs_apply ( const lathe::morph_3d& from, const animation::skeleton& bones, stock::list < float >& weights );

	void morphs_playing ( const animation::shelf_model& model, const graphics::mesh_item& item, stock::list < float >& out );

	void morphs_drawn ( const world::world& in, world::entity one, graphics::mesh_item& item );

}