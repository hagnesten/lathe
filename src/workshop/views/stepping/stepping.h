#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/text/text.h"
#include "graphics/canvas/canvas.h"
#include "graphics/meshes/meshes.h"
#include "gui/nodes/nodes.h"
#include "workshop/shell/shell.h"
#include "workshop/stepping/stepping.h"

#define STEPPING_LIST 260.0f
#define STEPPING_LIST_NARROW 200.0f
#define STEPPING_FIELDS 380.0f
#define STEPPING_FIELDS_NARROW 260.0f
#define STEPPING_NARROW 900.0f
#define STEPPING_TIGHT 760.0f
#define STEPPING_ICON 16.0f
#define STEPPING_NOTE 420.0f
#define STEPPING_MARGIN 14.0f
#define STEPPING_DOT 2.0f
#define STEPPING_LIT 3.0f
#define STEPPING_MARK 0.012f

namespace workshop {

	void views_stepping ( shell& made );

	void views_stepping_empty ( shell& made, const world::world* in, const stepping_edit& edit, const stock::text& why, stock::text& wanted );

	void views_stepping_bar ( shell& made, const stepping_edit& edit, bool tight, stock::text& wanted );

	void views_stepping_list ( shell& made, const stepping_edit& edit, float wide, stock::text& wanted );

	void views_stepping_fields ( shell& made, const stepping_edit& edit, bool narrow, bool tight, stock::text& wanted );

	void views_stepping_way ( shell& made, const stepping_edit& edit, physics::tailor_step& step );

	bool views_stepping_numbers ( shell& made, const stepping_edit& edit, physics::tailor_step& step, bool narrow, bool& trying );

	void views_stepping_map ( shell& made, const stepping_edit& edit );

	void views_stepping_paint ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	bool views_stepping_offers ( const stepping_edit& edit, physics::tailor_way way );

	bool views_stepping_open ( const shell& made, const world::world& in, stepping_edit& out, stock::text& why );

	bool views_stepping_scene ( const shell& made, const world::world& in, stepping_edit& out );

	const physics::tailor_step& views_stepping_shown ( const shell& made, const stepping_edit& edit );

	const char* views_stepping_name ( physics::tailor_way way );

	stock::text views_stepping_title ( const physics::tailor_step& step );

	gui::glyph views_stepping_glyph ( physics::tailor_way way );

	stock::text views_stepping_line ( const physics::tailor_step& step );

	void views_stepping_draw ( const shell& made, const world::world& in, const stepping_edit& edit, const double* eye, stock::list < graphics::mesh_line >& out );

}