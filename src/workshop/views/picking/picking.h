#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "graphics/canvas/canvas.h"
#include "workshop/shell/shell.h"
#include "workshop/views/animation/animation.h"

#define PICKING_ZOOM_STEP 1.25f
#define PICKING_ZOOM_MOST 200.0f
#define PICKING_ACROSS 40.0f
#define PICKING_BOX_LEAST 3.0f
#define PICKING_BOX_FILL 0.15f

namespace workshop {

	void views_picking_zoom ( gui::context& ui, sheet_zoom& near, float left, float scale, float length, bool over, bool ruler );

	void views_picking_box ( const shell& made, float left, float from_x, float from_y, float to_x, float to_y, graphics::canvas& paint );

	void views_picking_copies ( const shell& made, world::entity animator, const animation::clip_data& data, stock::list < key_copy >& out );

	void views_picking_each ( shell& made, const stock::list < key_copy >& copies, const char* action, const char* title, const char* rest );

	void views_picking_move ( shell& made, world::entity animator, const animation::clip_data& data );

	void views_picking_paste ( shell& made );

	void views_picking_everything ( shell& made, const animation::clip_data& data );

	void views_picking_dropped ( shell& made, const animation::clip_data& data, const sheet_box& box, const stock::list < sheet_row >& rows );

	bool views_picking_shortcut ( shell& made, const char* chord );

}