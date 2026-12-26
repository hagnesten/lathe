#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/resources/resources.h"
#include "gpu/device/device.h"
#include "graphics/sprites/sprites.h"
#include "graphics/sheaves/sheaves.h"
#include "graphics/shapes/shapes.h"
#include "graphics/glyphs/glyphs.h"
#include "ink/letters/letters.h"
#include "graphics/pictures/pictures.h"
#include "graphics/shaped/shaped.h"
#include "graphics/cords/cords.h"
#include "graphics/meshes/meshes.h"
#include "graphics/texels/texels.h"
#include "graphics/holding/holding.h"
#include "graphics/post/post.h"
#include "graphics/probing/probing.h"
#include "graphics/behind/behind.h"
#include "graphics/mixing/mixing.h"
#include "graphics/filters/filters.h"
#include "graphics/flares/flares.h"
#include "graphics/hazes/hazes.h"
#include "graphics/clouds/clouds.h"
#include "graphics/creases/creases.h"
#include "graphics/traced/around/around.h"
#include "graphics/traced/crowding/crowding.h"
#include "graphics/traced/lamping/lamping.h"
#include "graphics/traced/creasing/creasing.h"
#include "graphics/traced/meeting/meeting.h"
#include "graphics/traced/relighting/relighting.h"
#include "graphics/traced/settling/settling.h"
#include "graphics/spreading/spreading.h"
#include "graphics/marking/marking.h"
#include "graphics/focusing/focusing.h"
#include "graphics/eclipsing/outlines/outlines.h"
#include "graphics/resolving/resolving.h"
#include "graphics/exposure/exposure.h"
#include "graphics/glows/glows.h"
#include "graphics/streaks/streaks.h"
#include "graphics/stills/developing/developing.h"
#include "graphics/steadying/steadying.h"
#include "graphics/scaling/scaling.h"
#include "graphics/enlarging/enlarging.h"
#include "graphics/grading/grading.h"
#include "graphics/lighting/lighting.h"
#include "graphics/beams/beams.h"
#include "graphics/fans/fans.h"
#include "graphics/readying/readying.h"
#include "graphics/flooding/flooding.h"
#include "graphics/stencils/stencils.h"
#include "graphics/coarse/coarse.h"
#include "graphics/coats/coats.h"
#include "graphics/vision/vision.h"

#define CANVAS_DEPTH 32
#define CANVAS_SAME_SCALE 0.001f
#define CANVAS_TARGETS_MOST 8
#define CANVAS_TARGET_IDLE 120

namespace graphics {

	struct scene_view {

		float view_projection [ 16 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f };
		float eye [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
		mesh_light light;
		solid_batch* standing = nullptr;
		stock::list < mesh_item > items;
		stock::list < decal_item > decals;
		stock::list < ribbon_point > ribbons;
		stock::list < shaped_mesh > shaped;
		stock::list < cord_mesh > cords;
		stock::list < streak_mover > movers;
		stock::list < filter_item > filters;
		stock::list < living_item > living;
		stock::list < splat_item > splats;
		stock::list < herd_item > herds;
		stock::list < water_item > waters;
		bool deep_filters = false;
		bool mark_filters = false;
		bool outlined = false;
		int32_t first_marked = 0;
		stock::list < flare_item > flares;
		flare_screen flare;
		haze_scene haze;
		cloud_layer clouds;
		double moved_over = 0.0;
		bool running = false;
		stock::list < surround_item > surrounds;
		stock::list < silver_item > silvers;
		stock::list < texel_look > looks;
		stock::list < mesh_line > lines;
		mesh_light over_light;
		stock::list < mesh_item > over_items;
		stock::list < mesh_line > over_lines;
		post_settings post;
		detail_settings detail;
		scaling_settings scaling;
		uint64_t camera = 0;
		stock::name into;
		int32_t into_size [ 2 ] = { };
		double time = 0.0;
		stock::list < models::material_shared > shared;
		wind_state wind;
		stock::name baked;
		float baked_strength = 1.0f;

	};

	struct model_spot {

		mesh_item item;
		double place [ 3 ] = { 0.0, 0.0, 0.0 };
		uint32_t layer = 0;

	};

	struct model_block {

		uint64_t source = 0;
		uint32_t stamp = 0;
		bool moving = false;
		stock::list < model_spot > spots;

	};

	struct model_batch {

		stock::list < model_block > blocks;
		int32_t used = 0;
		int64_t filled = 0;

	};

	struct scene_keep {

		uint64_t number = 0;
		solid_batch standing;
		model_batch models;
		scene_view view;
		stock::list < scene_view > others;
		stock::list < scene_view > pictures;

	};

	struct scene_size {

		int32_t width = 0;
		int32_t height = 0;
		int32_t lit_width = 0;
		int32_t lit_height = 0;
		int32_t shown_width = 0;
		int32_t shown_height = 0;

	};

	struct scene_target {

		gpu::texture color;
		gpu::texture shown;
		gpu::texture light;
		gpu::texture lensed;
		gpu::texture depth;
		gpu::texture drawn;
		behind_picture behind;
		mixing_picture mixing;
		veil_picture veil;
		crease_picture creases;
		gpu::texture gloss;
		meeting_picture met;
		settling_picture settled;
		relighting_picture relit;
		meeting_picture spilling;
		settling_picture spilled;
		meeting_picture sunning;
		settling_picture sunned;
		meeting_picture lamping;
		meeting_picture creasing;
		settling_picture lamped;
		lamping_choice lamps;
		meeting_picture crowding;
		settling_picture crowded;
		crowding_choice crowd;
		spread_picture spread;
		mark_picture marks;
		focus_picture focus;
		filter_picture filtered;
		flare_picture flared;
		haze_picture hazed;
		cloud_picture clouded;
		streak_picture motion;
		mirror_picture mirror;
		silver_picture silvers;
		eclipse_view sifted;
		held_marks held;
		gpu::bind_set drawn_set;
		int32_t samples = 1;
		post_chain chain;
		post_chain softer;
		glow_picture glow;
		exposure_around around;
		grading_rows grading;
		int32_t width = 0;
		int32_t height = 0;
		int32_t lit_width = 0;
		int32_t lit_height = 0;
		int32_t shown_width = 0;
		int32_t shown_height = 0;
		int64_t used = 0;
		bool taken = false;

	};

	struct scene_request {

		scene_view view;
		int32_t target = -1;
		float place [ 2 ] = { };
		float size [ 2 ] = { };
		still_order* still = nullptr;

	};

	enum class canvas_kind : int32_t {

		SHAPE,
		SPRITE,
		TEXT,
		CRISP,
		MULTIPLY,
		MESH,
		SHEAF,
		LAID

	};

	struct canvas_sheaf_draw {

		gpu::buffer instances;
		gpu::texture page;
		int32_t first = 0;
		int32_t count = 0;
		bool crisp = false;
		bool cut = false;
		float camera [ 16 ] = { };

	};

	struct canvas_run {

		gpu::texture page;
		int32_t first = 0;
		int32_t count = 0;
		bool crisp = false;

	};

	struct canvas_item {

		canvas_kind kind = canvas_kind::SHAPE;
		int32_t first = 0;
		int32_t count = 0;
		int32_t clip [ 4 ] = { 0, 0, 0, 0 };
		int32_t cut = STENCIL_NONE;
		int32_t coat = COATS_NONE;

	};

	struct canvas_stencil {

		int32_t first = 0;
		int32_t count = 0;
		int32_t page = STENCIL_NONE;

	};

	struct canvas_cut {

		int32_t stencil = STENCIL_NONE;
		bool outside = false;
		float edge = 0.0f;

	};

	struct canvas_board {

		coarse_layer layer;
		stock::name name;

	};

	struct canvas {

		gpu::device on;
		shape_drawer shapes;
		sprite_drawer sprites;
		sprite_drawer crisp;
		glyph_drawer text;
		ink::letter_shelf letters;
		picture_cache pictures;
		mesh_drawer meshes;
		texel_state texels;
		bool meshes_tried = false;
		resolving_drawer resolving;
		behind_drawer behind;
		mixing_drawer mixing;
		outline_state outlines;
		crease_drawer creases;
		around_state around;
		around_state shading;
		around_state clear;
		meeting_drawer meeting;
		settling_drawer settling;
		relighting_drawer relighting;
		lamping_drawer lamping;
		lamping_drawer crowding;
		creasing_drawer creasing;
		streak_drawer streaks;
		post_drawer post;
		stock::list < filter_slot > filters;
		flare_drawer flares;
		haze_drawer hazes;
		cloud_drawer clouds;
		light_probe probe;
		gpu::format format = gpu::format::RGBA8_UNORM;
		beam_drawer beams;
		sprite_drawer normal_sprites;
		sprite_drawer multiply;
		fan_drawer solids;
		bool lights_tried = false;
		bool lights_ready = false;
		flood_drawer flood;
		bool flood_tried = false;
		bool flood_ready = false;
		fan_drawer skins;
		fan_drawer skins_crisp;
		bool skins_tried = false;
		bool skins_ready = false;
		stock::list < sprite > normal_pending;
		stock::list < int32_t > normal_pending_cuts;
		stock::list < int32_t > normal_cuts;
		bool normal_any = false;
		stock::list < stencil_page > stencil_pages;
		stock::list < canvas_stencil > stencils;
		stock::list < canvas_item > stencil_items;
		stock::list < canvas_cut > cuts;
		int32_t cut = STENCIL_NONE;
		bool stenciling = false;
		coat_shelf coats;
		int32_t coat = COATS_NONE;
		bool coats_tried = false;
		sprite_drawer laid;
		bool laid_tried = false;
		bool laid_ready = false;
		stock::list < stencil_page > coarse_pages;
		stock::list < coarse_layer > coarse;
		stock::list < canvas_item > coarse_items;
		stock::list < canvas_board > boards;
		bool coarsing = false;
		bool prepared = false;
		stock::list < canvas_run > runs;
		sheaf_shelf sheaves;
		stock::list < canvas_sheaf_draw > sheaf_draws;
		stock::list < light_layer > layers;
		stock::list < scene_target > targets;
		stock::list < exposure_eye > eyes;
		stock::list < steady_eye > steadied;
		stock::list < scaling_eye > scalings;
		bool timed = false;
		float smallest = 1.0f;
		stock::list < grading_table > tables;
		stock::list < scene_request > scenes;
		int32_t scene_count = 0;
		int64_t frame = 0;
		stock::list < canvas_item > items;
		int32_t clips [ CANVAS_DEPTH ] [ 4 ] = { };
		int32_t clip_depth = 0;
		float transforms [ CANVAS_DEPTH ] [ 6 ] = { };
		int32_t transform_depth = 0;
		int32_t width = 0;
		int32_t height = 0;
		float camera [ 16 ] = { };
		stock::text problem;
		stock::text content_root;
		pack_crew* packs = nullptr;
		prime_crew* priming = nullptr;
		still_order* still = nullptr;
		vision_drawer vision;
		stock::list < vision_box > visions;

	};

	void canvas_scene_clear ( scene_view& view );

	bool canvas_scene_held ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target );

	bool canvas_scene_alone ( const scene_view& view );

	bool canvas_scene_shadows ( canvas& paint, gpu::commands list, scene_view& view, const scene_target& target );

	bool canvas_scene_traced ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, gpu::texture& light );

	bool canvas_scene_soften ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, scene_target& target );

	bool canvas_clouds_start ( canvas& paint );

	bool canvas_scene_overcast ( canvas& paint, gpu::commands list, scene_view& view );

	bool canvas_scene_clouds ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, scene_target& target );

	bool canvas_scene_veil ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, scene_target& target );

	bool canvas_scene_haze ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, scene_target& target );

	bool canvas_scene_flares ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, gpu::texture& light, scene_target& target );

	bool canvas_scene_filter ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, bool light, gpu::texture from, scene_target& target, gpu::texture& out );

	bool canvas_scene_finish ( canvas& paint, gpu::commands list, const scene_view& view, gpu::texture light, scene_target& target, gpu::texture into );

	steady_eye* canvas_steady ( canvas& paint, uint64_t camera, int32_t width, int32_t height );

	exposure_eye* canvas_eye ( canvas& paint, uint64_t camera );

	const grading_table* canvas_table ( canvas& paint, gpu::commands list, stock::name path );

	bool canvas_start ( canvas& paint, gpu::device on, gpu::format target );

	void canvas_stop ( canvas& paint );

	void canvas_begin ( canvas& paint, int32_t width, int32_t height );

	void canvas_note ( canvas& paint, canvas_kind kind, int32_t first, int32_t count );

	void canvas_place ( const canvas& paint, float x, float y, float& out_x, float& out_y );

	float canvas_scale ( const canvas& paint );

	float canvas_turn ( const canvas& paint );

	void canvas_shape ( canvas& paint, const shape& one );

	void canvas_rectangle ( canvas& paint, float x, float y, float width, float height, const float* color );

	void canvas_rounded ( canvas& paint, float x, float y, float width, float height, float radius, const float* color );

	void canvas_frame ( canvas& paint, float x, float y, float width, float height, float radius, float thickness, const float* color );

	void canvas_circle ( canvas& paint, float x, float y, float radius, const float* color );

	void canvas_line ( canvas& paint, float x0, float y0, float x1, float y1, float width, const float* color );

	void canvas_sprite ( canvas& paint, gpu::texture page, const float* source, float x, float y, float width, float height, const float* tint );

	bool canvas_picture ( canvas& paint, const stock::text& path, float x, float y, float width, float height );

	void canvas_sprite_placed ( canvas& paint, const sprite& one, bool crisp );

	bool canvas_game_picture ( canvas& paint, const stock::text& path, const float* center, const float* size, float angle, const float* window, const float* tint, bool flip_x, bool flip_y, bool crisp, const char* normals = nullptr );

	void canvas_sheaf_ask ( picture_slot& slot, const sprite_sheaf& from, const sheaf_run& run, float scale );

	void canvas_sheaf_windows ( canvas& paint, const sprite_sheaf& from, sheaf_slot& slot );

	bool canvas_sheaf ( canvas& paint, const sprite_sheaf& from, const float* affine, const sheaf_run* runs, int32_t run_count );

	void canvas_normal_note ( canvas& paint, const sprite& placed, const char* normals, const float* window );

	bool canvas_lights_start ( canvas& paint );

	bool canvas_skins_start ( canvas& paint );

	bool canvas_stencils_start ( canvas& paint );

	bool canvas_coarse_start ( canvas& paint );

	bool canvas_coarse_open ( canvas& paint, float x, float y, float step, int32_t across, int32_t down );

	void canvas_coarse_close ( canvas& paint );

	bool canvas_coarse_render ( canvas& paint, gpu::commands list );

	bool canvas_board_open ( canvas& paint, stock::name name, int32_t across, int32_t down );

	void canvas_board_close ( canvas& paint );

	bool canvas_boards_render ( canvas& paint, gpu::commands list );

	bool canvas_layer_render ( canvas& paint, gpu::commands list, const coarse_layer& one );

	bool canvas_scenes_start ( canvas& paint, int32_t samples );

	int32_t canvas_scene_probed ( canvas& paint );

	bool canvas_ready ( canvas& paint, const ready_wish& wish );

	bool canvas_game_mesh ( canvas& paint, const stock::text& path, const float* points, const float* corners, int32_t count, const float* tint, bool crisp );

	void canvas_picture_feed ( canvas& paint, const stock::text& path, int32_t width, int32_t height, const uint8_t* rgba, uint64_t version );

	bool canvas_live_picture ( canvas& paint, const stock::text& key, int32_t width, int32_t height, const uint8_t* rgba, uint64_t version, float x, float y, float shown_width, float shown_height );

	bool canvas_picture_made ( canvas& paint, const stock::text& key, picture_maker maker, float x, float y, float width, float height );

	bool canvas_live ( canvas& paint, const stock::text& key, const stock::text& name, int32_t width, int32_t height, const stock::list < stock::list < uint8_t > >& levels, uint64_t version );

	bool canvas_live_pieces ( canvas& paint, const stock::text& key, const stock::text& name, int32_t width, int32_t height, int32_t levels, stock::list < live_piece >&& pieces, uint64_t version );

	void canvas_own_pictures ( const canvas& paint, stock::list < mesh_item >& items );

	void canvas_own_materials ( canvas& paint, scene_view& view );

	picture_sight canvas_sight ( canvas& paint, const stock::text& key, const stock::text& name );

	void canvas_sight_item ( canvas& paint, const mesh_item& item, const scene_view& view, int32_t width, int32_t height );

	int32_t canvas_reload ( canvas& paint, const stock::text& path );

	void canvas_material ( canvas& paint, stock::name path, const models::material& look );

	int32_t canvas_smoothing ( canvas& paint, int32_t wanted );

	bool canvas_scene ( canvas& paint, const scene_view& view,float x, float y, float width, float height );

	int32_t canvas_target ( canvas& paint, const scene_size& size, int32_t samples = 1 );

	void canvas_target_drop ( canvas& paint, const scene_target& target );

	void canvas_target_end ( canvas& paint, scene_target& target );

	float canvas_sized ( canvas& paint, const scene_view& view );

	bool canvas_scene_movers ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, scene_target& target );

	bool canvas_scene_moved ( canvas& paint, gpu::commands list, const scene_view& view, gpu::texture& light, scene_target& target );

	bool canvas_traced_start ( canvas& paint );

	void canvas_traced_end ( canvas& paint );

	bool canvas_rays_given ( const canvas& paint );

	bool canvas_lamps_fit ( canvas& paint, bool wanted, scene_target& target );

	bool canvas_creased_fit ( canvas& paint, bool wanted, scene_target& target );

	bool canvas_scene_gloss ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, const float* view_projection, bool wanted );

	bool canvas_crowd_rays ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, meeting_view& from );

	bool canvas_shade_rays ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, meeting_view& from, bool sunned, bool lamped );

	bool canvas_rays_fit ( canvas& paint, const scene_target& target, float rays, meeting_picture& met, settling_picture& settled );

	bool canvas_relit_fit ( canvas& paint, bool wanted, const meeting_picture& met, relighting_picture& relit );

	bool canvas_scene_rays ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, const float* view_projection );

	bool canvas_scene_creases ( const scene_view& view );

	bool canvas_scene_nearby ( const scene_view& view );

	bool canvas_scene_marks ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, const float* view_projection );

	bool canvas_scene_spread ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, const float* view_projection );

	bool canvas_scene_sift ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, const float* seen );

	bool canvas_scene_surfaces ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, const float* view_projection );

	bool canvas_scene_draw ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, const float* view_projection, const mesh_light& light, bool over );

	bool canvas_scene_light ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, const float* seen );

	bool canvas_scene_lensed ( canvas& paint, gpu::commands list, scene_view& view, scene_target& target );

	bool canvas_scenes_render ( canvas& paint, gpu::commands list );

	bool canvas_lights ( canvas& paint, const flat_lighting& lighting, float x, float y, float width, float height );

	void canvas_casters ( canvas& paint, const flat_lighting& lighting, float x, float y );

	bool canvas_glows ( canvas& paint, const flat_lighting& lighting, float x, float y, light_layer& layer );

	bool canvas_surface ( canvas& paint, gpu::commands list, const light_layer& layer );

	bool canvas_lights_render ( canvas& paint, gpu::commands list );

	void canvas_targets_settle ( canvas& paint, bool everything );

	bool canvas_letters ( canvas& paint, const fonts::face& font, uint32_t face_id, float size, const fonts::text_layout& layout, float x, float y, const float* color, fonts::text_layout& plain );

	void canvas_text ( canvas& paint, const fonts::face& font, uint32_t face_id, float size, const fonts::text_layout& layout, float x, float y, const float* color );

	void canvas_clip_push ( canvas& paint, float x, float y, float width, float height );

	void canvas_clip_pop ( canvas& paint );

	void canvas_transform_push ( canvas& paint, const float* affine );

	void canvas_transform_pop ( canvas& paint );

	bool canvas_coats_start ( canvas& paint );

	void canvas_coat ( canvas& paint, const coat_wish* wish );

	const stock::text* canvas_coat_picture ( const canvas& paint );

	bool canvas_coat_shape ( canvas& paint, const shape& placed );

	bool canvas_stencil_open ( canvas& paint );

	int32_t canvas_stencil_close ( canvas& paint );

	void canvas_cut_by ( canvas& paint, int32_t stencil, bool outside, float edge );

	const stencil_cut* canvas_cut_read ( const canvas& paint, int32_t cut, const float* shift, float step, stencil_cut& out );

	bool canvas_stencils_render ( canvas& paint, gpu::commands list );

	bool canvas_prepare ( canvas& paint );

	bool canvas_items_draw ( canvas& paint, gpu::commands list, const stock::list < canvas_item >& items, int32_t first, int32_t count, const coarse_layer* layer = nullptr );

	bool canvas_upload ( canvas& paint, gpu::commands list );

	bool canvas_draw ( canvas& paint, gpu::commands list );

}