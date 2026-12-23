#pragma once

#include "play/drawing/drawing.h"
#include "graphics/surrounds/surrounds.h"

namespace play {

	void surrounding_gather ( world::world& in, const drawing_eye& eye, stock::list < graphics::surround_item >& out );

}