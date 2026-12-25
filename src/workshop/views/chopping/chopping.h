#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/text/text.h"
#include "graphics/canvas/canvas.h"
#include "graphics/meshes/meshes.h"
#include "physics/breaking/cuts/cuts.h"
#include "workshop/handling/handling.h"
#include "workshop/chopping/chopping.h"
#include "workshop/shell/shell.h"

#define CHOPPING_CUTS 260.0f
#define CHOPPING_FIELDS 340.0f
#define CHOPPING_NARROW 900.0f
#define CHOPPING_TIGHT 760.0f
#define CHOPPING_CUTS_NARROW 170.0f
#define CHOPPING_FIELDS_NARROW 230.0f
#define CHOPPING_APART_NARROW 80.0f
#define CHOPPING_CELL 72.0f
#define CHOPPING_ICON 16.0f
#define CHOPPING_PIECE 56.0f
#define CHOPPING_LABEL 64.0f
#define CHOPPING_REACH 1.5f
#define CHOPPING_NOTE 420.0f
#define CHOPPING_SHORTEST 6.0f

namespace workshop {

	void views_chopping ( shell& made );

	void views_chopping_bar ( shell& made, const chopping_edit& edit, bool narrow, bool tight, stock::text& wanted );

	void views_chopping_sides ( shell& made, const stock::text& count );

	void views_chopping_cuts ( shell& made, const chopping_edit& edit, bool narrow, stock::text& wanted );

	void views_chopping_fields ( shell& made, const chopping_edit& edit, bool narrow, bool tight, stock::text& wanted );

	bool views_chopping_numbers ( shell& made, physics::cut_step& step, bool narrow, bool& trying );

	void views_chopping_pieces ( shell& made, const chopping_edit& edit );

	bool views_chopping_open ( const shell& made, const world::world& in, chopping_edit& out );

	stock::text views_chopping_title ( const physics::cut_step& step );

	gui::glyph views_chopping_glyph ( physics::cut_way way );

	stock::text views_chopping_line ( const physics::cut_step& step );

	bool views_chopping_scene ( const shell& made, const world::world& in, chopping_edit& out );

	stock::vector3 views_chopping_offset ( const shell& made, const play::break_thing& what, const physics::shard_piece& piece );

	void views_chopping_items ( const shell& made, const world::world& in, const chopping_edit& edit, const stock::vector3d& origin, stock::list < graphics::mesh_item >& out );

	void views_chopping_draw ( const shell& made, const chopping_edit& edit, const double* eye, stock::list < graphics::mesh_line >& out );

	void views_chopping_blade ( const shell& made, graphics::canvas& paint );

	int32_t views_chopping_under ( const shell& made, const chopping_edit& edit, const handle_view& view, float px, float py );

	bool views_chopping_drag ( shell& made, const world::world& in, const handle_view& view, bool started );

	void views_chopping_slice ( shell& made, const chopping_edit& edit, const handle_view& view );

}