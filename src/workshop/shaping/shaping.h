#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "world/world/world.h"
#include "workshop/keyframes/keyframes.h"
#include "animation/skeletal/shelf/shelf.h"

namespace workshop {

	void shaping_shown ( const world::world& in, world::entity one, const animation::shelf_model& model, const shown_figure& shown, animation::pose& out );

	void shaping_still ( world::world& in, const shown_figure& shown, stock::list < uint64_t >& posed );

}