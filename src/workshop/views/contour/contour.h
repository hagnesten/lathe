#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/text/text.h"
#include "graphics/canvas/canvas.h"
#include "sdk/lathe/lathe.h"
#include "workshop/shell/shell.h"

#define CONTOUR_POINT 8.0f
#define CONTOUR_MIDDLE 5.0f
#define CONTOUR_REACH 7.0f

namespace workshop {

	struct contour_grip {

		int32_t index = -1;
		bool between = false;

	};

	void views_contour_rows ( shell& made, const world::world& in, world::entity one, stock::text& pending );

	void views_contour_row ( shell& made, const lathe::outline_2d& outline, int32_t index, stock::text& pending );

	world::entity views_contour_shown ( const shell& made, const world::world& in, lathe::outline_2d& out );

	bool views_contour_used ( const world::world& in, world::entity one );

	stock::vector2 views_contour_center ( const world::world& in, world::entity one );

	void views_contour_to_screen ( const shell& made, const world::world& in, world::entity one, stock::vector2 point, float x, float y, float width, float height, float& sx, float& sy );

	stock::vector2 views_contour_to_point ( const shell& made, const world::world& in, world::entity one, float x, float y, float width, float height, float px, float py, bool snap );

	contour_grip views_contour_grab ( const shell& made, const world::world& in, world::entity one, const lathe::outline_2d& outline, float x, float y, float width, float height, float px, float py );

	bool views_contour_input ( shell& made, float x, float y, float width, float height );

	void views_contour_draw ( const shell& made, const world::world& in, graphics::canvas& paint, float x, float y, float width, float height );

}