#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/resources/resources.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/device/device.h"
#include "graphics/instances/instances.h"
#include "graphics/solids/solids.h"
#include "graphics/batches/batches.h"
#include "graphics/skinning/skinning.h"
#include "graphics/reliefs/reliefs.h"
#include "models/model/model.h"
#include "image/picture/picture.h"

#define MESH_INSTANCE_BYTES 112
#define MESH_MATERIAL_PICTURES 5
#define MESH_DRAW_DATA 128
#define MESH_LINE_BYTES 28
#define MESH_LAMPS_MOST 64
#define MESH_LAMP_BYTES 64
#define MESH_LIGHT_HEAD_BYTES 576
#define MESH_LIGHT_SETUP 16
#define MESH_LIGHT_RING_KNOBS 17
#define MESH_LIGHT_SH 24
#define MESH_LIGHT_PANORAMA 33
#define MESH_LIGHT_OUTPUT 34
#define MESH_LIGHT_LAMPS_AT 36
#define MESH_OUTPUT_LIT 0
#define MESH_OUTPUT_ALBEDO 1
#define MESH_OUTPUT_NORMAL 2
#define MESH_OUTPUT_DEPTH 3
#define MESH_SKY_SIDE 4096
#define MESH_SKY_SH_SIDE 256
#define MESH_SKY_BRIGHTEST 60000.0f
#define MESH_SH_TERMS 9
#define MESH_LAMP_SETS_MOST 16
#define MESH_SHADOW_SIZE 2048
#define MESH_RINGS 4
#define MESH_RING_SIZE 1024
#define MESH_SHADOW_REACH 270.0f
#define MESH_RING_STEP 3.0f
#define MESH_RING_BLEND 0.15f
#define MESH_SHADOW_DEPTH 200.0f
#define MESH_SHADOW_BIAS_TEXELS 2.0f
#define MESH_SHADOW_NUDGE_TEXELS 1.5f
#define MESH_RING_MARGIN_TEXELS 3.0f
#define MESH_SHADOW_DRAW_DATA 80
#define MESH_LAMP_SHADOW_SIZE 2048
#define MESH_LAMP_TILE_SIZE 512
#define MESH_LAMP_TILES 16
#define MESH_LAMP_TILES_ACROSS 4
#define MESH_LAMP_MATRICES_AT 292
#define MESH_LAMP_NEAR 0.05f
#define MESH_LAMP_FACE_FIELD 1.6929693f
#define MESH_LAMP_SPOT_SPARE 1.1f
#define MESH_LAMP_FAR_CLEAR 4.0f
#define MESH_LIGHT_BYTES ( MESH_LIGHT_HEAD_BYTES + MESH_LAMPS_MOST * MESH_LAMP_BYTES + MESH_LAMP_TILES * 64 )
#define MESH_LIGHT_SKY 21
#define MESH_SKY_DRAW_DATA 128
#define MESH_SUN_DISC_BRIGHT 30.0f
#define MESH_PICTURE_FILES_MOST 512
#define MESH_BLEND_OPAQUE 0
#define MESH_BLEND_ALPHA 1
#define MESH_BLEND_ADD 2
#define MESH_DOT_SIDE 32
#define MESH_SHADOW_SETS_MOST 128
#define MESH_FILES_MOST 256
#define MESH_PICTURE_SIDE 8192
#define MESH_POINT_FLOATS 12

namespace graphics {

	static_assert ( sizeof ( solid_instance ) == MESH_INSTANCE_BYTES, "a batch's instances match the mesh shader's" );

	extern const char* const mesh_shader_source;

	extern const char* const mesh_line_source;

	extern const char* const mesh_shadow_source;

	extern const char* const mesh_sky_source;

	struct mesh_line {

		float from [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float to [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };

	};

	struct mesh_item {

		solid shape = solid::CUBE;
		float model [ 16 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f };
		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		float metal = 0.0f;
		float rough = 0.5f;
		float glow [ 3 ] = { 0.0f, 0.0f, 0.0f };
		bool casts = true;
		stock::text file;
		stock::text picture;
		float cutout = 0.0f;
		stock::text bumps;
		stock::text depths;
		float deep_near = 0.0f;
		float deep_far = 0.0f;
		float deep_thick = 0.0f;
		bool crisp = false;
		int32_t blend = MESH_BLEND_OPAQUE;
		bool round = false;
		bool animated = false;
		stock::text clip;
		float clip_time = 0.0f;
		bool loop = true;
		stock::list < stock::transform > pose;
		stock::list < float > weights;

	};

	struct mesh_model_slot {

		stock::text path;
		gpu::buffer points;
		gpu::buffer indices;
		stock::list < models::model_part > parts;
		stock::list < gpu::texture > pictures;
		stock::list < models::model_node > nodes;
		stock::list < models::model_clip > clips;
		stock::list < models::model_skin > skins;
		stock::list < int32_t > weight_firsts;
		skin_file skinning;
		models::model data;
		bool failed = false;
		bool uploaded = false;
		stock::text problem;
		int64_t used = 0;

	};

	struct mesh_picture_slot {

		stock::text path;
		gpu::texture texture;
		bool failed = false;
		bool uploaded = false;
		stock::text problem;

	};

	struct mesh_shadow_set {

		uint32_t texture = 0;
		gpu::bind_set set;

	};

	struct mesh_lamp {

		float position [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float range = 10.0f;
		float color [ 3 ] = { 1.0f, 1.0f, 1.0f };
		bool spot = false;
		float toward [ 3 ] = { 0.0f, 0.0f, -1.0f };
		float outer = 0.7071068f;
		float inner = 0.8660254f;
		bool shadows = false;
		int32_t shadow_first = -1;
		int32_t shadow_tiles = 0;

	};

	struct mesh_light {

		float sun [ 3 ] = { -0.35f, -1.0f, -0.55f };
		float sun_color [ 3 ] = { 1.0f, 0.97f, 0.92f };
		float ambient [ 3 ] = { 0.22f, 0.24f, 0.28f };
		bool sun_shadows = false;
		int32_t rings = MESH_RINGS;
		float shadow_reach = MESH_SHADOW_REACH;
		float ring_step = MESH_RING_STEP;
		float ring_blend = MESH_RING_BLEND;
		double origin [ 3 ] = { 0.0, 0.0, 0.0 };
		float shadow_matrices [ MESH_RINGS ] [ 16 ] = { };
		bool shadow_ready = false;
		float lamp_matrices [ MESH_LAMP_TILES ] [ 16 ] = { };
		int32_t lamp_tiles = 0;
		bool lamp_shadows_ready = false;
		bool sky = false;
		float sky_top [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float sky_horizon [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float sky_ground [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float sky_light = 0.5f;
		float sun_size = 1.0f;
		float sky_turn = 0.0f;
		float sky_intensity = 1.0f;
		stock::text sky_picture;
		mesh_lamp lamps [ MESH_LAMPS_MOST ];
		int32_t lamp_count = 0;
		int32_t output = MESH_OUTPUT_LIT;
		float output_axis [ 4 ] = { 0.0f, 0.0f, -1.0f, 0.0f };
		float output_scale = 1.0f;

	};

	struct mesh_lamp_set {

		uint32_t buffer = 0;
		int64_t offset = 0;
		uint32_t sky = 0;
		gpu::bind_set set;

	};

	struct mesh_material_set {

		uint32_t pictures [ MESH_MATERIAL_PICTURES ] = { };
		gpu::bind_set set;

	};

	struct mesh_drawer {

		gpu::device on;
		gpu::shader vertex;
		gpu::shader pixel;
		gpu::bind_layout layouts [ 4 ];
		gpu::pipeline pipeline;
		gpu::pipeline glass;
		gpu::pipeline shine;
		stock::list < int32_t > blended;
		stock::list < float > blended_far;
		gpu::shader line_vertex;
		gpu::shader line_pixel;
		gpu::bind_layout line_layouts [ 4 ];
		gpu::pipeline lines;
		gpu::shader shadow_vertex;
		gpu::shader shadow_pixel;
		gpu::bind_layout shadow_layouts [ 4 ];
		gpu::pipeline shadow_pipeline;
		gpu::texture shadow_color;
		gpu::texture shadow_depth;
		gpu::sampler shadow_filter;
		gpu::texture lamp_shadow_color;
		gpu::texture lamp_shadow_depth;
		int32_t lamp_shadow_binding = 0;
		int32_t shadow_picture_binding = 0;
		int32_t shadow_picture_filter_binding = 0;
		stock::list < mesh_shadow_set > shadow_sets;
		stock::list < mesh_picture_slot > picture_files;
		gpu::shader sky_vertex;
		gpu::shader sky_pixel;
		gpu::bind_layout sky_layouts [ 4 ];
		gpu::pipeline sky_pipeline;
		gpu::sampler sky_filter;
		int32_t sky_binding = 0;
		int32_t sky_filter_binding = 0;
		int32_t panorama_binding = 0;
		int32_t panorama_filter_binding = 0;
		stock::text sky_path;
		gpu::texture sky_picture;
		int32_t sky_levels = 0;
		float sky_sh [ MESH_SH_TERMS * 3 ] = { };
		stock::text sky_problem;
		gpu::bind_set panorama_set;
		uint32_t panorama_texture = 0;
		int32_t shadow_size = MESH_SHADOW_SIZE;
		gpu::buffer points;
		gpu::buffer indices;
		bool filled = false;
		solid_set solids;
		instance_memory instances;
		solid_picks picks;
		instance_memory lamp_memory;
		stock::list < mesh_lamp_set > lamp_sets;
		stock::list < mesh_model_slot > files;
		skin_state skinned;
		relief_state reliefs;
		stock::text content_root;
		gpu::texture white;
		gpu::texture flat;
		gpu::texture dot;
		gpu::sampler picture_filter;
		bool white_filled = false;
		stock::list < mesh_material_set > materials;
		int32_t material_bindings [ MESH_MATERIAL_PICTURES ] = { };
		int32_t picture_filter_binding = 0;
		int32_t lamp_binding = 0;
		int32_t shadow_binding = 0;
		int32_t shadow_filter_binding = 0;
		int32_t draws = 0;
		stock::text problem;

	};

	bool meshes_begin ( mesh_drawer& drawer, gpu::device on, gpu::format color, gpu::format depth );

	void meshes_end ( mesh_drawer& drawer );

	bool meshes_sky_begin ( mesh_drawer& drawer, gpu::device on, gpu::format color, gpu::format depth );

	void meshes_sky_data ( const mesh_light& light, const float* view_projection, const float* eye, float* out );

	bool meshes_sky_load ( mesh_drawer& drawer, gpu::commands list, const stock::text& path );

	void meshes_sky_sh ( const image::picture& panorama, float* out );

	void meshes_sky_basis ( const float* d, float* out );

	bool meshes_sky_ready ( const mesh_drawer& drawer, const mesh_light& light );

	gpu::texture meshes_sky_texture ( const mesh_drawer& drawer );

	gpu::bind_set meshes_panorama_set ( mesh_drawer& drawer );

	bool meshes_fill ( mesh_drawer& drawer, gpu::commands list );

	bool meshes_draw ( mesh_drawer& drawer, gpu::commands list, const float* view_projection, const float* eye, float pixels_high, const mesh_light& light, const solid_batch* standing, const mesh_item* items, int32_t count );

	bool meshes_draw_solids ( mesh_drawer& drawer, gpu::commands list, const mesh_item* items, int32_t count, bool casters_only );

	bool meshes_draw_ranges ( mesh_drawer& drawer, gpu::commands list, int32_t level, const int32_t* firsts, const int32_t* counts );

	bool meshes_draw_batch ( mesh_drawer& drawer, gpu::commands list, const float* matrix, const float* eye, float pixels_high, const double* origin, const solid_batch& standing );

	bool meshes_lines_begin ( mesh_drawer& drawer, gpu::device on, gpu::format color, gpu::format depth );

	bool meshes_draw_lines ( mesh_drawer& drawer, gpu::commands list, const float* view_projection, const mesh_line* lines, int32_t count );

	bool meshes_shadows_begin ( mesh_drawer& drawer, gpu::device on );

	void meshes_shadow_matrix ( const mesh_light& light, int32_t ring, float* out );

	float meshes_ring_reach ( const mesh_light& light, int32_t ring );

	float meshes_ring_depth ( const mesh_light& light, int32_t ring );

	bool meshes_shadow_pass ( mesh_drawer& drawer, gpu::commands list, mesh_light& light, const solid_batch* standing, const mesh_item* items, int32_t count );

	void meshes_lamp_tiles ( mesh_light& light );

	void meshes_lamp_matrix ( const mesh_lamp& lamp, int32_t face, float* out );

	bool meshes_lamp_shadow_pass ( mesh_drawer& drawer, gpu::commands list, mesh_light& light, const solid_batch* standing, const mesh_item* items, int32_t count );

	bool meshes_shadow_casters ( mesh_drawer& drawer, gpu::commands list, const float* matrix, const float* eye, float pixels_high, const double* origin, const solid_batch* standing, const mesh_item* items, int32_t count );

	int32_t meshes_instances_write ( mesh_drawer& drawer, const mesh_item* items, int32_t count, bool casters_only, int32_t* firsts, int32_t* counts, int64_t& offset );

	int32_t meshes_file ( mesh_drawer& drawer, const stock::text& path );

	void meshes_file_fill ( mesh_drawer& drawer, mesh_model_slot& made );

	int32_t meshes_reload ( mesh_drawer& drawer, const stock::text& path );

	int32_t meshes_file_find ( const mesh_drawer& drawer, const stock::text& path );

	bool meshes_files_upload ( mesh_drawer& drawer, gpu::commands list );

	bool meshes_draw_files ( mesh_drawer& drawer, gpu::commands list, const mesh_item* items, int32_t count, bool casters_only );

	gpu::bind_set meshes_lamp_set ( mesh_drawer& drawer, int64_t offset );

	gpu::bind_set meshes_material_set ( mesh_drawer& drawer, const gpu::texture* pictures );

	gpu::texture meshes_file_picture ( const mesh_model_slot& file, int32_t index, gpu::texture fallback );

	void meshes_file_pose ( const mesh_model_slot& file, const mesh_item& item, stock::list < stock::matrix4 >& deltas );

	const models::model_clip* meshes_file_clip ( const mesh_model_slot& file, const mesh_item& item, float& time );

	void meshes_file_weights ( const mesh_model_slot& file, const mesh_item& item, stock::list < float >& out );

	uint64_t meshes_pose_key ( const mesh_item& item );

	bool meshes_item_points ( mesh_drawer& drawer, int32_t slot, const mesh_item& item, bool bound, gpu::buffer& buffer, int64_t& offset );

	bool meshes_draw_skinned ( mesh_drawer& drawer, gpu::commands list, const float* constants, int32_t constants_size, gpu::bind_set lamps, const mesh_item* items, int32_t count, bool casters_only );

	void meshes_point_write ( const models::model_vertex& vertex, float* out );

	int32_t meshes_picture_file ( mesh_drawer& drawer, const stock::text& path );

	gpu::texture meshes_picture_found ( const mesh_drawer& drawer, const stock::text& path );

	bool meshes_pictures_upload ( mesh_drawer& drawer, gpu::commands list );

	gpu::bind_set meshes_shadow_material ( mesh_drawer& drawer, gpu::texture picture );

	bool meshes_draw_pictures ( mesh_drawer& drawer, gpu::commands list, const mesh_item* items, int32_t count, bool casters_only );

	bool meshes_draw_blended ( mesh_drawer& drawer, gpu::commands list, const float* constants, gpu::bind_set lamps, const float* eye, const mesh_item* items, int32_t count );

	void meshes_blended_order ( mesh_drawer& drawer, const float* eye, const mesh_item* items, int32_t count );

	gpu::texture meshes_picture ( mesh_drawer& drawer, gpu::commands list, const models::model_image& image );

	gpu::texture meshes_picture_plain ( mesh_drawer& drawer, gpu::commands list, const image::picture& plain );

	void meshes_lamp_write ( const mesh_lamp& lamp, float* out );

	void meshes_light_head ( const mesh_light& light, int32_t shadow_size, float* out );

}