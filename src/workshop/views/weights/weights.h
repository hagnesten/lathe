#pragma once

#include "stock/essentials/integers/integers.h"
#include "graphics/canvas/canvas.h"
#include "workshop/shell/shell.h"

#define WEIGHTS_VIEW_DOT 3.0f

namespace workshop {

	world::entity views_weights_skin ( const shell& made, const world::world& in );

	void views_weights_color ( float share, float* out );

	void views_weights_draw ( shell& made, const world::world& in, graphics::canvas& paint, float x, float y, float width, float height );

	bool views_weights_input ( shell& made, float x, float y, float width, float height );

	void views_weights_finish ( shell& made, world::world& in );

	void views_weights_tools ( shell& made );

}