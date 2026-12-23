#pragma once

#include "stock/containers/list/list.h"
#include "graphics/filters/filters.h"
#include "play/drawing/drawing.h"
#include "world/world/world.h"

namespace play {

	void filtering_gather ( world::world& in, const drawing_eye& eye, stock::list < graphics::filter_item >& out );

}