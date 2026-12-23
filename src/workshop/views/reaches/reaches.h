#pragma once

#include "stock/essentials/integers/integers.h"
#include "graphics/canvas/canvas.h"
#include "world/world/world.h"
#include "workshop/shell/shell.h"

#define REACHES_VIEW_HEIGHT 1080.0f

namespace workshop {

	void views_reaches_draw ( const shell& made, const world::world& in, world::entity one, graphics::canvas& paint, float x, float y, float width, float height );

}