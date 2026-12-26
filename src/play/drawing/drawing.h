#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "world/links/transforms/transforms.h"
#include "world/ramps/ramps.h"
#include "code/loader/host/host.h"
#include "graphics/canvas/canvas.h"
#include "play/depths/depths.h"

#define DRAWING_SYSTEM "lathe_draw_shapes"
#define DRAWING_MESHES_SYSTEM "lathe_draw_meshes"
#define DRAWING_HEIGHT 10.0f
#define DRAWING_EYES_MOST 16
#define DRAWING_SLANTED 16
#define DRAWING_PICTURES_MOST 8
#define DRAWING_PARTICLE_RATE_MOST 1000000.0f
#define DRAWING_WIND_TAKES 2.0f
#define DRAWING_EYE_MIXED 17

namespace play {

	struct lineup_state;

	struct lineup_shelf;

	struct drawing_eye {

		stock::vector3d place;
		stock::quaternion turn;
		float field_y = 60.0f;
		float near = 0.1f;
		float far = 1000.0f;
		float background [ 4 ] = { 0.09f, 0.1f, 0.12f, 1.0f };
		graphics::post_settings post;
		graphics::detail_settings detail;
		graphics::scaling_settings scaling;
		lathe::photo_3d photo;
		float flat = 0.0f;
		float shift [ 2 ] = { };
		float part [ 4 ] = { 0.0f, 0.0f, 1.0f, 1.0f };
		uint64_t camera = 0;
		world::entity seer;
		uint32_t sees = LATHE_LAYERS_ALL;

	};

	struct drawing_seat {

		world::entity one;
		uint64_t key = 0;
		bool whole = false;

	};

	struct drawing_box {

		float left = 0.0f;
		float top = 0.0f;
		float width = 0.0f;
		float height = 0.0f;

	};

	struct drawing_smear {

		float open = 0.0f;
		float most = 0.0f;
		bool flat = false;

	};

	struct drawing_emitter {

		stock::name picture;
		float start [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		float end [ 4 ] = { 1.0f, 1.0f, 1.0f, 0.0f };
		float numbers [ 7 ] = { 0.3f, 0.1f, 20.0f, 2.0f, 2.0f, 25.0f, 1.0f };
		uint32_t blend = 1;
		uint32_t most = 500;
		uint32_t layers = 1;
		int32_t order = 0;
		uint64_t key = 0;
		world::placed_transform placed;
		world::ramp over_life;
		drawing_smear smear;
		float wind = 0.0f;
		graphics::wind_state air;

	};

	struct drawing_camera {

		double x = 0.0;
		double y = 0.0;
		float height = DRAWING_HEIGHT;
		float background [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
		float pixels = 0.0f;
		uint32_t sees = LATHE_LAYERS_ALL;
		bool coarse = false;

	};

	struct drawing_item {

		world::entity one;
		world::placed_transform placed;
		uint64_t key = 0;
		depths_place depth;
		bool sprite = false;
		bool tiles = false;
		bool grains = false;
		bool ribbon = false;
		double slid [ 2 ] = { };

	};

	struct drawing_frame {

		double x = 0.0;
		double y = 0.0;
		float scale = 1.0f;
		float left = 0.0f;
		float top = 0.0f;
		float width = 0.0f;
		float height = 0.0f;
		float step = 1.0f;
		bool snap = false;
		uint32_t sees = LATHE_LAYERS_ALL;

	};

	void drawing_add ( world::schedule& plan, code::module_output* output );

	void drawing_shapes ( world::system_context& context );

	void drawing_flat_view ( world::world& in, const code::module_output& output, const drawing_camera& camera, float width, float height, lineup_state& kept, int32_t stencils_most );

	bool drawing_coarse ( const code::module_output& output, const drawing_frame& frame );

	void drawing_stencils ( world::world& in, const code::module_output& output, const drawing_frame& frame, lineup_state& kept, int32_t most );

	void drawing_tell_stencils ( const world::system_context& context, const code::module_output& output, lineup_shelf& shelf );

	bool drawing_coat_of ( const world::world& in, world::entity one, const world::placed_transform& placed, const drawing_frame& frame, graphics::coat_wish& out );

	void drawing_coat ( const world::world& in, const code::module_output& output, const drawing_frame& frame, const lineup_state& kept, int32_t i );

	void drawing_flat_item ( world::world& in, const code::module_output& output, const drawing_frame& frame, lineup_state& kept, int32_t i );

	void drawing_pictures ( const world::world& in, const code::module_output& output, const lineup_state& kept, const drawing_frame& frame, int32_t first, int32_t count );

	bool drawing_lit_2d ( world::world& in );

	world::placed_transform drawing_place ( const world::world& in, world::entity one );

	drawing_camera drawing_find_camera ( world::world& in, float width, float height );

	drawing_camera drawing_camera_read ( const world::world& in, world::entity one, float width, float height );

	drawing_item drawing_item_of ( const world::world& in, world::entity one );

	float drawing_turn ( const stock::quaternion& rotation );

	lathe::shape drawing_shape ( const world::world& in, const drawing_item& item, const drawing_frame& view );

	void drawing_grid ( const drawing_frame& view, float* out );

	void drawing_snap ( const drawing_frame& view, float* center, const float* size );

	void drawing_meshes ( world::system_context& context );

	bool drawing_find_eye ( world::world& in, drawing_eye& out );

	void drawing_eye_mix ( const drawing_eye& live, const drawing_eye& other, float share, drawing_eye& out );

	int32_t drawing_seats ( world::world& in, int32_t cameras, drawing_seat* out );

	bool drawing_whole ( const lathe::vector4& view );

	bool drawing_part ( const lathe::vector4& view, float width, float height, drawing_box& out );

	void drawing_look_read ( const world::world& in, world::entity one, drawing_eye& out );

	void drawing_eye_read ( world::world& in, const drawing_seat& from, drawing_eye& out );

	void drawing_into_pictures ( world::world& in, double time, graphics::scene_keep& kept );

	void drawing_scene_view ( world::world& in, const drawing_eye& eye, float aspect, graphics::scene_keep& kept );

	uint64_t drawing_game ( graphics::scene_keep& kept );

	void drawing_apart ( uint64_t game, graphics::scene_view& out );

	void drawing_view_fill ( world::world& in, const drawing_eye& eye, float aspect, graphics::scene_keep& kept, graphics::scene_view& out );

	void drawing_item_place ( world::world& in, world::entity one, const stock::vector3d& origin, graphics::mesh_item& item );

	void drawing_files_gather ( world::world& in, const stock::vector3d& origin, uint32_t sees, graphics::model_batch& kept, stock::list < graphics::mesh_item >& out );

	void drawing_file_read ( world::world& in, world::entity one, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::mesh_item >& out );

	void drawing_sprites_gather ( world::world& in, const stock::vector3d& origin, const stock::vector3& forward, uint32_t sees, stock::list < graphics::mesh_item >& out );

	void drawing_sprite_place ( const world::placed_transform& placed, const stock::vector3d& origin, const stock::vector3& forward, uint32_t facing, const float* size, const float* pivot, graphics::mesh_item& item );

	double drawing_seconds ( const world::world& in, double fallback );

	void drawing_particles_gather ( world::world& in, const stock::vector3d& origin, const stock::vector3& forward, double fallback, uint32_t sees, stock::list < graphics::mesh_item >& out, const drawing_smear& smear = { } );

	drawing_smear drawing_smear_of ( const drawing_eye& eye );

	void drawing_smear_card ( const stock::vector3& went, const stock::vector3& forward, float depth, float size, const drawing_smear& smear, graphics::mesh_item& item );

	void drawing_emitter_spawn ( const drawing_emitter& made, const stock::vector3d& origin, const stock::vector3& forward, double now, stock::list < graphics::mesh_item >& out );

	graphics::solid drawing_shape ( uint32_t shape );

	bool drawing_material ( const world::world& in, world::entity one, graphics::mesh_item& item );

	bool drawing_solid_read ( world::world& in, world::entity one, const stock::vector3d& origin, uint32_t sees, graphics::mesh_item& out );

	void drawing_clip_read ( world::world& in, world::entity one, graphics::mesh_item& item );

	drawing_frame drawing_frame_of ( const drawing_camera& camera, float width, float height );

	bool drawing_picture ( const world::world& in, const drawing_item& item, const drawing_frame& view, code::module_picture& out );

	void drawing_lay ( const drawing_item& item, const drawing_frame& view, const float* size, const float* pivot, code::module_picture& out );

	void drawing_middle ( const drawing_frame& view, const stock::vector3d& position, const float* size, const float* pivot, float angle, float* out );

	bool drawing_skin ( const world::world& in, world::entity one, const drawing_frame& view, stock::list < float >& points, stock::list < float >& corners, code::module_mesh& out );

	int32_t drawing_rank ( const drawing_item& item );

	bool drawing_lights_2d ( world::world& in, const drawing_frame& frame, lineup_state& kept, graphics::flat_lighting& out );

	graphics::flat_light drawing_light_2d ( const world::world& in, world::entity one, const drawing_frame& frame, const lathe::light_2d& lamp );

	void drawing_point ( const drawing_frame& frame, double x, double y, stock::list < float >& out );

	void drawing_post_read ( const world::world& in, const lathe::post_3d& from, graphics::post_settings& out );

	void drawing_exposure_read ( const lathe::exposure_3d& from, graphics::exposure_settings& out );

	void drawing_lens_read ( const lathe::lens_3d& from, float field_y, graphics::lens_settings& out );

	void drawing_grading_read ( const world::world& in, const lathe::grading_3d& from, graphics::grading_settings& out );

	void drawing_shared_gather ( world::world& in, stock::list < models::material_shared >& out );

	float drawing_carried ( float age );

	void drawing_wind_read ( world::world& in, stock::vector3d eye, graphics::wind_state& out );

	void drawing_focus_read ( const world::world& in, const lathe::focus_3d& from, const drawing_eye& eye, graphics::focus_settings& out );

	void drawing_movers_gather ( world::world& in, const drawing_eye& eye, double over, double step, stock::list < graphics::streak_mover >& out );

	void drawing_mover_place ( const world::placed_transform& placed, const stock::vector3d& origin, float* out );

	void drawing_fog_read ( world::world& in, graphics::fog_state& out );

	world::entity drawing_sky_read ( world::world& in, float shown, graphics::mesh_light& out );

	void drawing_light ( world::world& in, const stock::vector3d& origin, const lathe::photo_3d& photo, graphics::mesh_light& out );

	void drawing_sky_color ( const lathe::vector4& shown, float bright, float* out );

	bool drawing_lamp_before ( const graphics::mesh_lamp& one, const graphics::mesh_lamp& other );

	uint32_t drawing_layers ( const world::world& in, world::entity one );

	int32_t drawing_order ( const world::world& in, world::entity one );

	void drawing_lamps_order ( stock::list < graphics::mesh_lamp >& lamps );

	void drawing_eye_matrix ( const drawing_eye& eye, float aspect, float* view_projection );

}