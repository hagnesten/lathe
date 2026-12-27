#pragma once

#include "stock/essentials/integers/integers.h"
#include "graphics/canvas/canvas.h"
#include "play/drawing/drawing.h"
#include "stock/containers/list/list.h"
#include "workshop/shell/shell.h"

#define SCENE_PICK 12.0f
#define SCENE_MARK 8.0f
#define SCENE_LEAST_SCALE 4.0
#define SCENE_MOST_SCALE 1024.0
#define SCENE_ZOOM 1.2
#define SCENE_GRID_LEAST 16.0
#define SCENE_MARGIN 1.0
#define SCENE_FRAME_MOST 96.0
#define SCENE_MOVE 0
#define SCENE_TURN 1
#define SCENE_SIZE 2
#define SCENE_HANDLE 6.0f
#define SCENE_HANDLE_REACH 28.0f
#define SCENE_TURN_LEAST 66.0f
#define SCENE_CORNERS_LEAST 24.0f
#define SCENE_ARROW 44.0f
#define SCENE_ARROW_HEAD 10.0f
#define SCENE_ARROW_FROM 9.0f
#define SCENE_ARROW_REACH 6.0f
#define SCENE_AXIS_BOTH 0
#define SCENE_AXIS_X 1
#define SCENE_AXIS_Y 2
#define SCENE_TURN_SNAP 15.0
#define SCENE_SIZE_SNAP 0.25
#define SCENE_SIZE_LEAST 0.05
#define SCENE_BAND_LEAST 3.0f
#define SCENE_TAG_RADIUS 4.0f
#define SCENE_PREPARING 64.0f
#define SCENE_BAND_FILL 0.12f
#define SCENE_HALF_TURN 3.14159265358979323846
#define SCENE_QUARTER ( SCENE_HALF_TURN * 0.5 )

namespace workshop {

	struct scene_cuts {

		stock::list < world::entity > stencils;
		stock::list < int32_t > places;

	};

	void views_scene ( shell& made );

	void views_scene_frame ( shell& made, float width, float height );

	void views_scene_move ( shell& made, float x, float y, float width, float height );

	void views_scene_band ( shell& made, const world::world& in, float x, float y, float width, float height );

	void views_scene_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_scene_grid ( const shell& made, graphics::canvas& paint, float x, float y, float width, float height );

	void views_scene_grid_lines ( double from, double to, double step, int32_t most, stock::list < double >& out );

	void views_scene_order ( const shell& made, const world::world& in, stock::list < play::drawing_item >& out );

	void views_scene_entity ( const shell& made, const world::world& in, world::entity one, graphics::canvas& paint, float x, float y, float width, float height, bool over );

	void views_scene_ropes ( const shell& made, const world::world& in, graphics::canvas& paint, float x, float y, float width, float height );

	void views_scene_collider ( const shell& made, world::world& in, world::entity one, graphics::canvas& paint, float x, float y, float width, float height );

	bool views_scene_map_hit ( const shell& made, const world::world& in, const play::drawing_item& item, float x, float y, float width, float height, float px, float py );

	play::drawing_frame views_scene_view_frame ( const shell& made, float x, float y, float width, float height );

	void views_scene_stencils ( const shell& made, const world::world& in, const stock::list < play::drawing_item >& items, graphics::canvas& paint, float x, float y, float width, float height, scene_cuts& out );

	void views_scene_cut ( const world::world& in, world::entity one, const scene_cuts& cuts, int32_t below, graphics::canvas& paint );

	void views_scene_art ( const shell& made, const world::world& in, world::entity one, graphics::canvas& paint, float x, float y, float width, float height );

	void views_scene_pictures ( const shell& made, const world::world& in, world::entity one, const world::placed_transform& placed, graphics::canvas& paint, float x, float y, float width, float height );

	void views_scene_map_bounds ( const shell& made, const world::world& in, world::entity one, const world::placed_transform& placed, graphics::canvas& paint, float x, float y, float width, float height, const float* color );

	bool views_scene_hit ( const shell& made, const world::world& in, const play::drawing_item& item, float x, float y, float width, float height, float px, float py );

	bool views_scene_local ( const world::world& in, world::entity one, double& x, double& y, double& z );

	bool views_scene_place ( const world::world& in, world::entity one, double& x, double& y );

	void views_scene_local_from ( const world::world& in, world::entity one, double wx, double wy, double& lx, double& ly );

	void views_scene_to_screen ( const scene_camera& camera, float x, float y, float width, float height, double wx, double wy, float& sx, float& sy );

	void views_scene_to_world ( const scene_camera& camera, float x, float y, float width, float height, float sx, float sy, double& wx, double& wy );

	uint64_t views_scene_pick ( const shell& made, const world::world& in, float x, float y, float width, float height, float px, float py );

	void views_scene_preparing ( const shell& made, graphics::canvas& paint, float x, float y, float width, float height );

	void views_scene_tag ( const shell& made, graphics::canvas& paint, const char* words, float left, float middle, float edge );

	void views_scene_words ( const shell& made, graphics::canvas& paint, const char* words, float x, float y, const float* color );

	float views_words_top ( const shell& made, float top, float height );

	double views_scene_step ( double scale );

	bool views_scene_pictured ( const world::world& in, world::entity one );

	bool views_scene_ribboned ( const world::world& in, world::entity one, float* half, float* middle );

	void views_scene_extent ( const world::world& in, world::entity one, float* half, float* middle );

	bool views_scene_spot_write ( shell& made, const world::world& in, world::entity one, double lx, double ly, double lz );

	void views_scene_lift ( shell& made, const world::world& in, world::entity one, int32_t axis, double wx, double wy );

	int32_t views_scene_arrow ( const shell& made, const world::world& in, float x, float y, float width, float height, float px, float py );

	void views_scene_arrows ( const shell& made, graphics::canvas& paint, float sx, float sy );

	void views_scene_hover ( shell& made, const world::world& in, float x, float y, float width, float height, float px, float py );

	void views_scene_handles ( const shell& made, const world::world& in, world::entity one, float x, float y, float width, float height, float* corners, float& turn_x, float& turn_y );

	int32_t views_scene_grab ( const shell& made, const world::world& in, float x, float y, float width, float height, float px, float py );

	void views_scene_drag ( shell& made, const world::world& in, world::entity one, double wx, double wy, bool snap );

	bool views_scene_panel ( const shell& made, const world::world& in, world::entity one );

	double views_scene_snap ( double value, double step );

}