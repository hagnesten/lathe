#pragma once

#include "graphics/silvers/silvers.h"
#include "play/drawing/drawing.h"

namespace play {

	void silvering_gather ( world::world& in, const drawing_eye& eye, stock::list < graphics::silver_item >& out );

}