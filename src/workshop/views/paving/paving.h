#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "graphics/meshes/meshes.h"
#include "sdk/lathe/lathe.h"
#include "workshop/handling/handling.h"
#include "workshop/shell/shell.h"

#define PAVING_VIEW_REACH 9.0f
#define PAVING_VIEW_POINT 0.11f
#define PAVING_VIEW_MIDDLE 0.06f
#define PAVING_VIEW_FINE 12
#define PAVING_VIEW_SNAP 0.5

namespace workshop {

	struct path_grip {

		int32_t index = -1;
		bool between = false;

	};

	world::entity views_paving_shown ( const shell& made, const world::world& in, lathe::path_3d& out );

	path_grip views_paving_grab ( const world::world& in, world::entity one, const lathe::path_3d& path, const handle_view& view, float px, float py );

	bool views_paving_aim ( shell& made, const world::world& in, world::entity one, const lathe::path_3d& path, int32_t index, const handle_view& view, lathe::vector3& out );

	bool views_paving_input ( shell& made, const handle_view& view, bool over );

	void views_paving_lines ( const shell& made, const world::world& in, const double* eye, const float* color, stock::list < graphics::mesh_line >& out );

	void views_paving_grips ( const shell& made, const world::world& in, const handle_view& view, stock::list < graphics::mesh_item >& out );

	void views_paving_rows ( shell& made, const world::world& in, world::entity one, stock::text& pending );

	void views_paving_row ( shell& made, const lathe::path_3d& path, int32_t index, stock::text& pending );

}