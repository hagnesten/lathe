#pragma once

#include "stock/essentials/integers/integers.h"
#include "graphics/canvas/canvas.h"
#include "workshop/shell/shell.h"
#include "workshop/views/inspector/inspector.h"

#define MOLDING_VIEW_DOT 2.5f
#define MOLDING_VIEW_NUMBER 52.0f
#define MOLDING_VIEW_STEP 0.01

namespace workshop {

	world::entity views_molding_sprite ( const shell& made, const world::world& in );

	void views_molding_draw ( shell& made, const world::world& in, graphics::canvas& paint, float x, float y, float width, float height );

	bool views_molding_input ( shell& made, float x, float y, float width, float height );

	void views_molding_finish ( shell& made, world::world& in );

	void views_molding_tools ( shell& made );

	void views_molding_rows ( shell& made, const world::world& in, world::entity one, inspector_keying& keying, stock::text& pending );

}