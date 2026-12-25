#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "graphics/meshes/meshes.h"
#include "play/carving/carving.h"
#include "workshop/handling/handling.h"
#include "workshop/shell/shell.h"

#define HOLLOWING_VIEW_FAR 1.0e6f
#define HOLLOWING_VIEW_STEP 2.0f
#define HOLLOWING_VIEW_STEPS 256
#define HOLLOWING_VIEW_SHARE 0.25f
#define HOLLOWING_VIEW_NUMBER 52.0f
#define HOLLOWING_VIEW_DRAG 0.01

namespace workshop {

	world::entity views_hollowing_volume ( const shell& made, const world::world& in );

	bool views_hollowing_kinds ( const world::world& in, const uint8_t* cell, stock::list < stock::text >& out );

	bool views_hollowing_box ( const world::world& in, world::entity one, world::placed_transform& out );

	bool views_hollowing_met ( const world::world& in, world::entity one, const double* from, const float* toward, float& distance );

	bool views_hollowing_scene ( const shell& made, const world::world& in );

	bool views_hollowing_open ( shell& made, const world::world& in, world::entity one );

	bool views_hollowing_aim ( cell_brush& brush, const handle_view& view, float x, float y );

	void views_hollowing_stroke ( shell& made, world::world& in, world::entity one, const handle_view& view, bool first );

	bool views_hollowing_input ( shell& made, const handle_view& view, bool over );

	void views_hollowing_finish ( shell& made, world::world& in );

	void views_hollowing_draw ( const shell& made, const world::world& in, const double* eye, const float* color, stock::list < graphics::mesh_line >& out );

	bool views_hollowing_tools ( shell& made, float x, float y );

}