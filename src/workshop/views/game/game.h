#pragma once

#include "stock/essentials/integers/integers.h"
#include "graphics/canvas/canvas.h"
#include "workshop/shell/shell.h"

namespace workshop {

	void views_game ( shell& made );

	void views_game_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

}