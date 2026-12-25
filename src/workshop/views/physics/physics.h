#pragma once

#include "stock/essentials/integers/integers.h"
#include "graphics/canvas/canvas.h"
#include "graphics/meshes/meshes.h"
#include "gui/style/style.h"
#include "world/world/world.h"
#include "workshop/gauging/gauging.h"
#include "workshop/shell/shell.h"

#define PHYSICS_NARROW 700.0f
#define PHYSICS_WIDE 84.0f
#define PHYSICS_FORCE 152.0f
#define PHYSICS_TRACK 64.0f
#define PHYSICS_BAR 4.0f
#define PHYSICS_STATES 4

namespace workshop {

	void views_physics ( shell& made );

	void views_physics_bar ( shell& made, const play::readout& found, bool narrow );

	void views_physics_layers ( shell& made, int32_t first, int32_t count );

	void views_physics_bodies ( shell& made, const world::world& in, const play::readout& found, bool narrow );

	void views_physics_contacts ( shell& made, const world::world& in, const play::readout& found, bool narrow );

	void views_physics_joints ( shell& made, const world::world& in, const play::readout& found, bool narrow );

	void views_physics_head ( shell& made, const char* words, gauging_order by, float width );

	void views_physics_cell ( shell& made, const char* words, float width, gui::tone ink );

	void views_physics_name ( shell& made, const world::world& in, world::entity one, const char* words, const float* color );

	void views_physics_force ( shell& made, float force, float most, const char* unit, bool narrow );

	int32_t views_physics_state ( const play::readout_body& one );

	const float* views_physics_state_color ( int32_t state );

	bool views_physics_row ( shell& made, const char* key, int32_t index, bool picked );

	void views_physics_more ( shell& made, int32_t count );

	stock::text views_physics_between ( const world::world& in, world::entity a, world::entity b );

	stock::text views_physics_newtons ( float force, const char* unit );

	void views_physics_pick ( shell& made, const world::world& in, world::entity one );

	void views_physics_draw_solid ( const shell& made, world::world& in, const double* eye, stock::list < graphics::mesh_line >& out );

	void views_physics_draw_flat ( const shell& made, world::world& in, graphics::canvas& paint, float x, float y, float width, float height );

}