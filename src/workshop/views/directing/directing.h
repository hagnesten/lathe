#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "graphics/canvas/canvas.h"
#include "workshop/directing/directing.h"
#include "workshop/shell/shell.h"
#include "workshop/views/animation/animation.h"

#define CUTSCENE_LANE 26.0f
#define CUTSCENE_LANES_LEAST 4
#define CUTSCENE_EDGE 5.0f
#define CUTSCENE_NEAR 6.0f
#define CUTSCENE_THIN 6.0f
#define CUTSCENE_INSET 2.0f
#define CUTSCENE_PICTURE 0.36f
#define CUTSCENE_PICTURE_BESIDE 620.0f
#define CUTSCENE_ASPECT ( 16.0f / 9.0f )

namespace workshop {

	struct cut_block {

		uint64_t id = 0;
		lathe::cut_part part;
		stock::text label;

	};

	struct moved_motion {

		world::entity one;
		lathe::animation_3d own;
		world::store_handle words;

	};

	void views_directing ( shell& made );

	bool views_directing_load ( const shell& made, world::entity& scene, lathe::cutscene& what );

	void views_directing_bar ( shell& made, bool loaded, const lathe::cutscene& what );

	void views_directing_run ( shell& made, const lathe::cutscene& what );

	void views_directing_blocks ( const shell& made, world::entity scene, stock::list < cut_block >& out );

	int32_t views_directing_lanes ( const stock::list < cut_block >& blocks );

	sheet_box views_directing_box ( const shell& made, float x, float y, float width, float height, float span );

	stock::text views_directing_label ( const world::world& in, const lathe::cut_part& part );

	gui::glyph views_directing_glyph ( uint32_t kind );

	void views_directing_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_directing_ruler ( const shell& made, const sheet_box& box, float rate, float span, graphics::canvas& paint );

	void views_directing_block ( const shell& made, const sheet_box& box, const cut_block& one, graphics::canvas& paint );

	void views_directing_input ( shell& made, float x, float y, float width, float height );

	void views_directing_grab ( shell& made, const sheet_box& box, const stock::list < cut_block >& blocks, float px, float py );

	void views_directing_move ( shell& made, const sheet_box& box, const stock::list < cut_block >& blocks, const lathe::cutscene& what, bool free );

	float views_directing_near ( const shell& made, const sheet_box& box, const stock::list < cut_block >& blocks, const lathe::cutscene& what, float time );

	void views_directing_picture ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

}