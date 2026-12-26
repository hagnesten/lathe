#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/matrices/matrices.h"
#include "graphics/canvas/canvas.h"
#include "world/links/transforms/transforms.h"
#include "workshop/shell/shell.h"

#define SPACE_FIELD_Y 60.0f
#define SPACE_NEAR 0.05f
#define SPACE_FAR 5000.0f
#define SPACE_TURN 0.006f
#define SPACE_PITCH_MOST 1.5f
#define SPACE_ZOOM 0.85f
#define SPACE_NEAREST 0.5f
#define SPACE_FARTHEST 2000.0f
#define SPACE_GRID_HALF 50
#define SPACE_GRID_MAJOR 10
#define SPACE_GRID_LIFT 0.0008
#define SPACE_GIZMO 0.3f
#define SPACE_DOTS_MOST 4096
#define SPACE_DOT 0.08f
#define SPACE_FRUSTUM 1.0f
#define SPACE_FRUSTUM_WIDE ( 16.0f / 9.0f )
#define SPACE_SUN_ARROW 1.5f
#define SPACE_DRAG_START 3.0f
#define SPACE_HIT_FAR 1.0e30f
#define SPACE_FLY_STEP_MOST 0.1
#define SPACE_FLY_SLOWEST 2.0f
#define SPACE_FLY_FASTEST 200.0f
#define SPACE_FLY_FAST 4.0f
#define SPACE_FOCUS_REACH 2.5f
#define SPACE_TOOL_SIDE 28.0f
#define SPACE_TAG_GAP 18.0f
#define SPACE_CORNER 0.09f
#define SPACE_RING_STEPS 48
#define SPACE_LAMP_MARK 0.35f

namespace workshop {

	bool views_space_wanted ( const world::world& in, uint32_t scene );

	void views_space ( shell& made, float x, float y, float width, float height );

	void views_space_panels ( shell& made, graphics::canvas& paint, const double* eye );

	void views_space_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_space_way ( const world::placed_transform& placed, const double* eye, const float* color, stock::list < graphics::mesh_line >& out );

	void views_space_frame ( shell& made );

	bool views_space_spread ( shell& made, const world::world& in, world::entity under, double least [ 3 ], double most [ 3 ] );

	void views_space_eye ( const scene_orbit& orbit, double* eye );

	void views_space_matrix ( const scene_orbit& orbit, float aspect, float* view_projection );

	void views_space_ray ( const scene_orbit& orbit, float x, float y, float width, float height, float px, float py, double* from, float* toward );

	uint64_t views_space_pick ( shell& made,const world::world& in, const double* from, const float* toward, float& distance );

	bool views_space_hit_box ( const world::placed_transform& placed, float size, const double* from, const float* toward, float& distance );

	bool views_space_counts ( const world::world& in, world::entity one, bool& solid );

	const scan_seen* views_space_scan ( const shell& made, const world::world& in, world::entity one );

	world::placed_transform views_space_body ( shell& made, const world::world& in, world::entity one );

	bool views_space_hit_faces ( shell& made, const world::world& in, world::entity one, const double* from, const float* toward, float& distance );

	double views_space_grid_along ( const view_grid& grid, const double* point, stock::vector3 axis );

	void views_space_grid ( const double* eye, bool dark, bool axes, const view_grid& grid, stock::list < graphics::mesh_line >& out );

	void views_space_modes ( shell& made, float x, float y );

	bool views_space_mode_button ( shell& made, const char* words, bool picked );

	void views_space_disc ( const world::placed_transform& placed, const lathe::vector2& size, const double* eye, const float* color, stock::list < graphics::mesh_line >& out );

	void views_space_panel ( const world::placed_transform& placed, const lathe::vector2& size, const double* eye, const float* color, stock::list < graphics::mesh_line >& out );

	void views_space_tube ( const world::placed_transform& placed, const lathe::vector2& size, const double* eye, const float* color, stock::list < graphics::mesh_line >& out );

	void views_space_dots ( const world::placed_transform& placed, const lathe::light_grid_3d& grid, const double* eye, const float* color, stock::list < graphics::mesh_line >& out );

	void views_space_box ( const world::placed_transform& placed, float size, const double* eye, const float* color, stock::list < graphics::mesh_line >& out );

	void views_space_rings ( const stock::vector3d& center, float radius, const double* eye, const float* color, stock::list < graphics::mesh_line >& out );

	void views_space_cone ( const world::placed_transform& placed, float range, float cone, const double* eye, const float* color, stock::list < graphics::mesh_line >& out );

	void views_space_camera ( const world::placed_transform& placed, const lathe::camera_3d& lens, const double* eye, const float* color, stock::list < graphics::mesh_line >& out );

	void views_space_gizmos ( const world::world& in, uint32_t scene, world::entity chosen, const double* eye, const float* color, stock::list < graphics::mesh_line >& out );

	void views_space_collider ( world::world& in, world::entity one, const double* eye, stock::list < graphics::mesh_line >& out );

	void views_space_apart ( const network_play& network, const world::world& in, const double* eye, stock::list < graphics::mesh_line >& out );

	void views_space_outline ( stock::list < graphics::mesh_line >& out, const double* eye, const stock::list < stock::vector3d >& outline, const float* color );

	void views_space_line ( stock::list < graphics::mesh_line >& out, const double* eye, const double* from, const double* to, const float* color );

	void views_space_move ( shell& made, const world::world& in, float x, float y, float width, float height );

	handle_view views_space_view ( const scene_orbit& orbit, float x, float y, float width, float height );

	void views_space_look ( scene_orbit& orbit, float dx, float dy );

	void views_space_pan ( scene_orbit& orbit, float dx, float dy, float height );

	void views_space_fly ( shell& made, const gui::pointer_state& pointer );

	void views_space_focus ( shell& made, const world::world& in );

	bool views_space_grab ( shell& made, const world::world& in, const handle_view& view, float px, float py );

	void views_space_steer ( shell& made, const world::world& in, const handle_view& view, float px, float py, bool snap );

	bool views_space_key ( const gui::pointer_state& pointer, char letter );

	stock::text views_space_amount ( const handle_drag& drag );

	void views_space_latches ( shell& made );

	bool views_space_latch ( shell& made, const world::world& in, const handle_view& view, float px, float py, stock::vector3& shift );

	void views_space_finish ( shell& made, const world::world& in, uint64_t id, const char* field, const char* beside, const char* word );

	bool views_space_nudge ( shell& made, const char* chord );

	handle_box views_space_sides ( shell& made, const world::world& in, world::entity one );

	void views_space_shifted ( const handle_drag& drag, stock::vector3 shift, stock::writer& out );

	void views_space_side ( handle_drag& drag, float pulled, double step, stock::vector3& shift, stock::writer& out );

	bool views_space_tool_button ( shell& made, const char* words, const char* action, gui::glyph shape, bool picked );

}