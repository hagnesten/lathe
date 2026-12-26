#pragma once

#include "stock/essentials/integers/integers.h"
#include "graphics/canvas/canvas.h"
#include "workshop/shell/shell.h"

#define WEBBING_VIEW_DOT 5.0f
#define WEBBING_VIEW_LIT 7.0f
#define WEBBING_VIEW_REACH 7.0f

namespace workshop {

	world::entity views_webbing_sprite ( const shell& made, const world::world& in );

	int32_t views_webbing_hit ( const shell& made, const animation::skin_mesh& mesh, float x, float y, float width, float height );

	void views_webbing_draw ( shell& made, const world::world& in, graphics::canvas& paint, float x, float y, float width, float height );

	bool views_webbing_input ( shell& made, float x, float y, float width, float height );

	bool views_webbing_start ( shell& made, world::world& in, world::entity one, int32_t point, double x, double y );

	void views_webbing_drag ( shell& made, world::world& in, world::entity one, double x, double y );

	void views_webbing_finish ( shell& made, world::world& in );

	void views_webbing_tools ( shell& made );

	bool views_webbing_own ( const world::world& in, world::entity one );

	void views_webbing_rows ( shell& made, const world::world& in, world::entity one, stock::text& pending );

}