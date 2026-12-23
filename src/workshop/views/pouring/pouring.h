#pragma once

#include "stock/essentials/integers/integers.h"
#include "graphics/canvas/canvas.h"
#include "workshop/shell/shell.h"

#define POURING_SIZES 6

namespace workshop {

	world::entity views_pouring_field ( const shell& made, const world::world& in );

	bool views_pouring_cell ( const shell& made, const world::world& in, world::entity one, float x, float y, float width, float height, double& cx, double& cy );

	void views_pouring_draw ( const shell& made, const world::world& in, graphics::canvas& paint, float x, float y, float width, float height );

	bool views_pouring_input ( shell& made, float x, float y, float width, float height );

	void views_pouring_stroke ( shell& made, world::world& in, world::entity one, double cx, double cy );

	void views_pouring_finish ( shell& made, world::world& in );

	void views_pouring_tools ( shell& made );

}