#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/names/names.h"
#include "gpu/resources/resources.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/device/device.h"
#include "graphics/air/painting/painting.h"
#include "graphics/baked/showing/showing.h"
#include "graphics/nights/nights.h"
#include "graphics/ribbons/ribbons.h"
#include "graphics/notes/notes.h"
#include "graphics/behind/behind.h"
#include "graphics/creases/creases.h"
#include "graphics/overcast/overcast.h"
#include "graphics/decals/decals.h"
#include "graphics/clouds/clouds.h"
#include "graphics/details/details.h"
#include "graphics/eclipsing/eclipses/eclipses.h"
#include "graphics/eclipsing/reaching/reaching.h"
#include "graphics/mirrors/mirrors.h"
#include "graphics/traced/sources/sources.h"
#include "graphics/mixing/mixing.h"
#include "graphics/instances/instances.h"
#include "graphics/lamps/lamps.h"
#include "graphics/lampshades/lampshades.h"
#include "graphics/holes/holes.h"
#include "graphics/herding/herding.h"
#include "graphics/living/living.h"
#include "graphics/shifting/shifting.h"
#include "graphics/slides/slides.h"
#include "graphics/pieces/pieces.h"
#include "graphics/sights/sights.h"
#include "graphics/sampling/sampling.h"
#include "graphics/solids/solids.h"
#include "graphics/surrounds/surrounds.h"
#include "graphics/silvers/silvers.h"
#include "graphics/batches/batches.h"
#include "graphics/standing/standing.h"
#include "graphics/skinning/skinning.h"
#include "graphics/rations/rations.h"
#include "graphics/reliefs/reliefs.h"
#include "graphics/repeats/repeats.h"
#include "graphics/shelves/shelves.h"
#include "graphics/reveals/reveals.h"
#include "graphics/grounds/grounds.h"
#include "graphics/stays/stays.h"
#include "graphics/switching/switching.h"
#include "graphics/materials/materials.h"
#include "graphics/palettes/palettes.h"
#include "graphics/givens/givens.h"
#include "graphics/fogs/fogs.h"
#include "graphics/liquids/liquids.h"
#include "graphics/overlaps/overlaps.h"
#include "graphics/packs/packs.h"
#include "graphics/priming/priming.h"
#include "graphics/trims/trims.h"
#include "graphics/wind/wind.h"
#include "graphics/splats/stowing/stowing.h"
#include "stock/containers/lookup/lookup.h"
#include "graphics/sheets/sheets.h"
#include "graphics/waters/waters.h"
#include "stock/containers/shared/shared.h"
#include "models/boxes/boxes.h"
#include "models/cores/cores.h"
#include "models/model/model.h"
#include "models/flesh/flesh.h"
#include "image/picture/picture.h"

#define MESH_DRAW_DATA 128
#define MESH_LINE_BYTES 28
#define MESH_STAGE_SORTED 0
#define MESH_STAGE_MIXED 1
#define MESH_STAGE_ADDED 2
#define MESH_STAGES 3
#define MESH_SLANTS 5
#define MESH_PICTURE_GROUPS 4
#define MESH_FEWER_SIDE 64
#define MESH_LAMPS_MOST 4096
#define MESH_LAMP_BYTES 96
#define MESH_LIGHT_HEAD_BYTES 768
#define MESH_LIGHT_SETUP 16
#define MESH_LIGHT_RING_KNOBS 17
#define MESH_LIGHT_SH 24
#define MESH_LIGHT_TIME 27
#define MESH_LIGHT_BEHIND 28
#define MESH_LIGHT_LAYERS 29
#define MESH_LIGHT_SUN_ACROSS 30
#define MESH_LIGHT_SUN_TALL 23
#define MESH_LIGHT_PANORAMA 33
#define MESH_LIGHT_OUTPUT 34
#define MESH_LIGHT_GRID 36
#define MESH_LIGHT_NEARBY 38
#define MESH_LIGHT_MIRROR 40
#define MESH_LIGHT_FOG 45
#define MESH_OUTPUT_GLOSS -3
#define MESH_OUTPUT_MARKS -2
#define MESH_OUTPUT_SOFT -1
#define MESH_OUTPUT_LIT 0
#define MESH_OUTPUT_ALBEDO 1
#define MESH_OUTPUT_NORMAL 2
#define MESH_OUTPUT_DEPTH 3
#define MESH_OUTPUT_SURFACE 4
#define MESH_SKY_SIDE 4096
#define MESH_SKY_SH_SIDE 256
#define MESH_SKY_BRIGHTEST 60000.0f
#define MESH_SH_TERMS 9
#define MESH_LAMP_SETS_MOST 32
#define MESH_PASS_ITEMS 27
#define MESH_RINGS 12
#define MESH_RINGS_NEAR 4
#define MESH_RINGS_ACROSS 4
#define MESH_RING_SIZE 1024
#define MESH_RING_SIZE_LEAST 256u
#define MESH_RING_SIZE_MOST 4096u
#define MESH_SHADOW_REACH 270.0f
#define MESH_RING_STEP 3.0f
#define MESH_RING_BLEND 0.15f
#define MESH_SHADOW_DEPTH 200.0f
#define MESH_RING_MARGIN_TEXELS 3.0f
#define MESH_RING_SLIDE_TEXELS 32.0f
#define MESH_LAMP_PLACE_STEPS 1024.0
#define MESH_SHADOW_DRAW_DATA 128
#define MESH_LIGHT_MORE 48
#define MESH_LIGHT_CLOUDS 49
#define MESH_LIGHT_QUALITY 51
#define MESH_LIGHT_SPILL 52
#define MESH_LIGHT_SAMPLES 53
#define MESH_LIGHT_RINGS_FAR 54
#define MESH_LIGHT_RINGS_SHEET 94
#define MESH_LIGHT_RINGS_FLOATS 164
#define MESH_LAMPS_AT 95
#define MESH_LAMP_TILE_ROWS 5
#define MESH_LAYERS_ALL 0xffffu
#define MESH_LAMP_REAL 65536.0f
#define MESH_LAMP_BAKED 131072.0f
#define MESH_ITEM_ADDS 131072.0f
#define MESH_ITEM_MARK 262144.0f
#define MESH_MARKS_MOST 63
#define MESH_VALUES_MOST 4
#define MESH_LAMP_POINT 0
#define MESH_LAMP_SPOT 1
#define MESH_LAMP_PANEL 2
#define MESH_LAMP_FLAT 0
#define MESH_LAMP_DISC 1
#define MESH_LAMP_TUBE 2
#define MESH_LAMP_BALL 3
#define MESH_LAMP_NEAR 0.05f
#define MESH_LAMP_FACE_FIELD 1.6929693f
#define MESH_LAMP_SPOT_SPARE 1.1f
#define MESH_LAMP_FAR_CLEAR 4.0f
#define MESH_LIGHT_BYTES_LEAST 4096
#define MESH_LIGHT_SKY 21
#define MESH_SKY_DRAW_DATA 128
#define MESH_SUN_DISC_BRIGHT 30.0f
#define MESH_PICTURE_FILES_MOST 512
#define MESH_BLEND_OPAQUE 0
#define MESH_BLEND_ALPHA 1
#define MESH_BLEND_ADD 2
#define MESH_CUT_SOLID -1.0f
#define MESH_DOT_SIDE 32
#define MESH_SHADOW_SETS_MOST 128
#define MESH_FILES_MOST 256
#define MESH_CARD_WHOLE 0.3f
#define MESH_POINT_FLOATS 14

namespace graphics {

	extern const char* const mesh_shader_source;

	extern const char* const mesh_line_source;

	struct mesh_line {

		float from [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float to [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };

	};

	struct crowding_choice;

	struct lamping_choice;

	struct mesh_item {

		solid shape = solid::CUBE;
		float model [ 16 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f };
		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		float metal = 0.0f;
		float rough = 0.5f;
		float glow [ 3 ] = { 0.0f, 0.0f, 0.0f };
		bool casts = true;
		stock::name file;
		bool passing = false;
		stock::name material;
		float own [ 4 ] = { };
		models::material_shared values [ MESH_VALUES_MOST ];
		int32_t value_count = 0;
		stock::name picture;
		float cutout = 0.0f;
		stock::name bumps;
		stock::name depths;
		float deep_near = 0.0f;
		float deep_far = 0.0f;
		float deep_thick = 0.0f;
		bool crisp = false;
		int32_t blend = MESH_BLEND_OPAQUE;
		bool round = false;
		bool animated = false;
		stock::name clip;
		float clip_time = 0.0f;
		bool loop = true;
		stock::list < stock::transform > pose;
		stock::list < float > weights;
		stock::list < stock::name > materials;
		bool others = false;
		uint32_t layers = 1;
		uint32_t mark = 0;
		int32_t order = 0;
		bool liquid = false;
		float fill = 0.0f;
		float lean [ 2 ] = { };
		float top [ 4 ] = { };
		stock::shared < mesh_sheet > sheet;
		int32_t sheet_first = 0;
		int32_t sheet_count = 0;
		int32_t part = 0;
		int32_t ribbon_first = 0;
		int32_t ribbon_count = 0;
		int32_t look = -1;
		int32_t baked = -1;
		uint64_t baked_key = 0;
		float baked_strength = 0.0f;
		stock::name laid_from;
		bool laid = false;
		bool own_finish = false;
		int32_t caster = -1;
		bool bright = false;

	};

	struct mesh_model_slot {

		stock::name path;
		float low [ 3 ] = { };
		float high [ 3 ] = { };
		float spread = RATIONS_WHOLE;
		trim_file trim;
		gpu::buffer points;
		gpu::buffer indices;
		stock::list < models::model_part > parts;
		stock::list < gpu::texture > pictures;
		stock::list < stock::text > packing;
		stock::list < models::model_node > nodes;
		stock::list < models::model_clip > clips;
		stock::list < models::model_skin > skins;
		stock::list < models::model_box > boxes;
		stock::list < models::model_core > cores;
		stock::list < int32_t > weight_firsts;
		models::flesh flesh;
		stock::list < int32_t > flesh_joints;
		skin_file skinning;
		flake_file flaked;
		models::model data;
		bool failed = false;
		bool uploaded = false;
		stock::text problem;
		int64_t used = 0;
		bool held = false;
		bool spare = false;
		bool shaped = false;
		uint64_t version = 0;
		uint64_t asked = 0;
		bool passing = false;

	};

	struct mesh_picture_slot {

		stock::name path;
		bool shown = true;
		models::material_packing how = models::material_packing::SMALL;
		models::material_packing made = models::material_packing::SMALL;
		stock::text packing;
		gpu::texture texture;
		bool failed = false;
		bool uploaded = false;
		stock::text problem;
		int64_t used = 0;
		bool held = false;
		bool spare = false;
		stock::list < stock::list < uint8_t > > live;
		int32_t live_width = 0;
		int32_t live_height = 0;
		int32_t kept_width = 0;
		int32_t kept_height = 0;
		uint64_t live_version = 0;
		stock::list < live_piece > pieces;
		int32_t live_levels = 0;
		int32_t kept_levels = 0;
		bool whole = false;
		image::picture_group group = image::picture_group::WORLD;
		int32_t fewer = 0;
		ration_ask ration;
		bool fixed = false;
		picture_sight sight;

	};

	struct mesh_shadow_set {

		uint32_t texture = 0;
		uint32_t values = 0;
		uint32_t filter = 0;
		gpu::bind_set set;

	};

	struct mesh_lamp {

		float position [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float range = 10.0f;
		float color [ 3 ] = { 1.0f, 1.0f, 1.0f };
		int32_t kind = MESH_LAMP_POINT;
		float toward [ 3 ] = { 0.0f, 0.0f, -1.0f };
		float outer = 0.7071068f;
		float inner = 0.8660254f;
		float across [ 3 ] = { 1.0f, 0.0f, 0.0f };
		float half_wide = 0.5f;
		float half_high = 0.5f;
		int32_t form = MESH_LAMP_FLAT;
		float wide = 0.0f;
		bool shadows = false;
		bool traced = false;
		bool crowded = false;
		int32_t shadow_first = -1;
		int32_t shadow_tiles = 0;
		uint64_t key = 0;
		uint64_t baked = 0;
		float weight = 0.0f;
		uint32_t layers = MESH_LAYERS_ALL;
		uint32_t casters = MESH_LAYERS_ALL;
		bool real = false;
		stock::name shade;
		float spread = 0.0f;
		float contact = 0.0f;

	};

	struct mesh_light {

		float sun [ 3 ] = { -0.35f, -1.0f, -0.55f };
		float sun_color [ 3 ] = { 1.0f, 0.97f, 0.92f };
		float ambient [ 3 ] = { 0.22f, 0.24f, 0.28f };
		bool sun_shadows = false;
		bool sun_traced = false;
		uint32_t sun_layers = MESH_LAYERS_ALL;
		uint32_t sun_casters = MESH_LAYERS_ALL;
		uint32_t sees = BATCH_LAYERS_ALL;
		float sun_contact = 0.0f;
		float sun_wide = 0.0f;
		stock::name sun_shade;
		float sun_across [ 3 ] = { 1.0f, 0.0f, 0.0f };
		float sun_tile [ 2 ] = { 1.0f, 1.0f };
		double sun_place [ 3 ] = { 0.0, 0.0, 0.0 };
		int32_t rings = MESH_RINGS_NEAR;
		float shadow_reach = MESH_SHADOW_REACH;
		float ring_step = MESH_RING_STEP;
		float ring_blend = MESH_RING_BLEND;
		int32_t ring_size = MESH_RING_SIZE;
		float quality = 2.0f;
		int32_t slanted = 1;
		int32_t fewer [ MESH_PICTURE_GROUPS ] = { };
		double origin [ 3 ] = { 0.0, 0.0, 0.0 };
		float time = 0.0f;
		float shadow_matrices [ MESH_RINGS ] [ 16 ] = { };
		bool shadow_ready = false;
		stock::list < lamp_tile > lamp_tiles;
		bool lamp_shadows_ready = false;
		bool sky = false;
		float sky_top [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float sky_horizon [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float sky_ground [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float sky_light = 0.5f;
		float sun_size = 1.0f;
		float sky_turn = 0.0f;
		float sky_intensity = 1.0f;
		stock::name sky_picture;
		air_look air;
		night_look night;
		stock::list < mesh_lamp > lamps;
		stock::list < surround_room > rooms;
		fog_state fog;
		int32_t output = MESH_OUTPUT_LIT;
		float output_axis [ 4 ] = { 0.0f, 0.0f, -1.0f, 0.0f };
		float output_scale = 1.0f;

	};

	struct mesh_lamp_set {

		uint32_t buffer = 0;
		int64_t offset = 0;
		int64_t size = 0;
		uint32_t sky = 0;
		uint32_t behind = 0;
		uint32_t deep = 0;
		uint32_t before = 0;
		uint32_t spread = 0;
		uint32_t cloud = 0;
		uint32_t traced = 0;
		uint32_t spilled = 0;
		uint32_t sunned = 0;
		uint32_t lamped = 0;
		uint32_t crowded = 0;
		uint32_t baked = 0;
		uint32_t silvers = 0;
		gpu::bind_set set;

	};

	struct mesh_material_set {

		uint32_t pictures [ MESH_MATERIAL_PICTURES ] = { };
		uint32_t values = 0;
		uint32_t filter = 0;
		gpu::bind_set set;

	};

	struct mesh_layer {

		const mesh_item* item = nullptr;
		float far = 0.0f;
		int32_t stage = 0;
		int32_t at = 0;

	};

	struct mesh_part_look {

		gpu::bind_set set;
		int32_t thin = -1;
		bool painted = false;
		bool lamps = false;
		float color [ 4 ] = { };
		float surface [ 4 ] = { };
		float glow [ 4 ] = { };

	};

	struct mesh_drawer {

		gpu::device on;
		gpu::shader vertex;
		gpu::shader pixel;
		gpu::bind_layout layouts [ 4 ];
		int32_t samples = 0;
		sampling_way way = sampling_way::PLAIN;
		sampled_pipeline opaque;
		sampled_pipeline glass [ 2 ];
		sampled_pipeline shine [ 2 ];
		sampled_pipeline mixed [ 2 ];
		behind_scene* behind = nullptr;
		int32_t behind_binding = 0;
		const crease_picture* nearby = nullptr;
		int64_t extra_bytes = 0;
		int64_t extra_at = 0;
		float* extra = nullptr;
		cloud_drawer* clouds = nullptr;
		const cloud_picture* clouded = nullptr;
		cloud_shadow shading;
		gpu::texture cloud_shade;
		int32_t cloud_binding = 0;
		bool surfacing = false;
		bool spreading = false;
		bool marking = false;
		bool glossing = false;
		meeting_kind meeting = meeting_kind::NONE;
		int32_t met_turn = 0;
		float met_spill = 0.0f;
		float spill = 0.0f;
		sampled_pipeline* met = nullptr;
		sampled_pipeline* met_over = nullptr;
		bool walks = false;
		gpu::texture traced;
		int32_t traced_binding = 0;
		gpu::texture spilled;
		int32_t spilled_binding = 0;
		gpu::texture sunned;
		int32_t sunned_binding = 0;
		showing_state baked;
		bool sun_lacking = false;
		gpu::texture lamped;
		int32_t lamped_binding = 0;
		const lamping_choice* lamped_by = nullptr;
		gpu::texture crowded;
		int32_t crowded_binding = 0;
		const crowding_choice* crowded_by = nullptr;
		gpu::texture spread;
		int32_t spread_binding = 0;
		int32_t deep_binding = 0;
		int32_t open_binding = 0;
		mirror_view mirror;
		int32_t before_binding = 0;
		int32_t facing_binding = 0;
		const stock::list < decal_item >* decals = nullptr;
		stock::list < decal_look > decal_looks;
		stock::list < uint64_t > decal_keys;
		stock::list < int32_t > decal_order;
		stock::list < mesh_lamp > no_lamps;
		stock::list < mesh_layer > blended;
		stock::list < const mesh_item* > leveled;
		stock::list < int32_t > levels;
		stock::list < overlap_box > overlaps;
		stock::list < mesh_item > blended_kept;
		int32_t blended_stages [ MESH_STAGES ] = { };
		mixing_scene mixing;
		bool mixing_open = false;
		bool mixes = false;
		gpu::shader line_vertex;
		gpu::shader line_pixel;
		gpu::bind_layout line_layouts [ 4 ];
		sampled_pipeline lines;
		gpu::shader shadow_vertex;
		gpu::shader shadow_pixel;
		gpu::bind_layout shadow_layouts [ 4 ];
		gpu::pipeline_desc shadow_desc;
		gpu::pipeline shadow_pipeline;
		hole_state holes;
		gpu::texture shadow_color;
		gpu::texture shadow_depth;
		gpu::sampler shadow_filter;
		lamp_shelf shelf;
		int32_t lamp_shadow_binding = 0;
		int32_t shadow_picture_binding = 0;
		int32_t shadow_picture_filter_binding = 0;
		int32_t shadow_values_binding = 0;
		stock::list < mesh_shadow_set > shadow_sets;
		stock::list < mesh_picture_slot > picture_files;
		pack_crew* packs = nullptr;
		prime_crew* priming = nullptr;
		switching_state switching;
		bool pours = false;
		int32_t packs_seen = 0;
		gpu::shader sky_vertex;
		gpu::shader sky_pixel;
		gpu::bind_layout sky_layouts [ 4 ];
		sampled_pipeline sky_pipeline;
		sampled_pipeline fog_pipeline;
		gpu::sampler sky_filter;
		int32_t sky_binding = 0;
		int32_t sky_rough_binding = 0;
		int32_t response_binding = 0;
		int32_t sky_filter_binding = 0;
		int32_t panorama_binding = 0;
		int32_t panorama_filter_binding = 0;
		stock::name sky_path;
		gpu::texture sky_picture;
		gpu::texture sky_rough;
		air_painter air;
		night_painter nights;
		surround_shelf surrounds;
		gpu::texture no_surrounds;
		int32_t surrounds_binding = 0;
		const silver_picture* silvers = nullptr;
		int32_t silvers_binding = 0;
		int32_t sky_even_binding = 0;
		ribbon_drawer ribbons;
		splat_state* splats = nullptr;
		splat_scene laid;
		bool airy = false;
		overcast_sky overcast;
		bool overcasts = false;
		bool carding = false;
		gpu::texture response;
		int32_t sky_wide = 0;
		float sky_sh [ MESH_SH_TERMS * 3 ] = { };
		stock::text sky_problem;
		gpu::bind_set panorama_set;
		uint32_t panorama_texture = 0;
		int32_t ring_size = 0;
		int32_t rings_across = 0;
		int32_t rings_down = 0;
		shadow_kept ring_keys [ MESH_RINGS ];
		reach_state reaching;
		stay_state stays;
		ground_state grounds [ GROUNDS_KEPT ];
		int32_t shadow_draws = 0;
		uint64_t loads = 0;
		ration_state rations;
		int64_t turn = 0;
		living_state living;
		herd_state herding;
		shift_state shifting;
		stock::list < water_item > waters;
		gpu::buffer points;
		gpu::buffer indices;
		gpu::buffer solid_corners;
		bool filled = false;
		solid_set solids;
		instance_memory instances;
		standing_state standing;
		palette_state palettes;
		instance_memory lamp_memory;
		int64_t lamp_size = 0;
		lamp_grid grid;
		stock::list < lampshade > lampshades;
		gpu::texture lampshade_pictures;
		int32_t lampshade_room = 0;
		int32_t lampshade_binding = 0;
		int32_t lampshade_filter_binding = 0;
		slide_drawer slides;
		stock::list < mesh_lamp_set > lamp_sets;
		stock::list < mesh_model_slot > files;
		int64_t held_seen = 0;
		bool patient = false;
		skin_state skinned;
		relief_state reliefs;
		sheet_state sheets;
		stock::text content_root;
		gpu::texture white;
		gpu::texture flat;
		gpu::texture dot;
		gpu::sampler picture_filter;
		gpu::sampler picture_clamp;
		gpu::sampler slant_filters [ MESH_SLANTS ];
		gpu::sampler slant_clamps [ MESH_SLANTS ];
		gpu::sampler whole_filters [ MESH_SLANTS ];
		gpu::sampler whole_clamps [ MESH_SLANTS ];
		int32_t slant = 0;
		int32_t fewer [ MESH_PICTURE_GROUPS ] = { };
		bool white_filled = false;
		stock::list < mesh_material_set > materials;
		stock::list < material_slot > looks;
		stock::lookup look_places;
		uint64_t look_changes = 0;
		finish_drawer finishing;
		stock::list < gpu::bind_set > kept_looks;
		stock::list < gpu::pipeline > kept_pipelines;
		stock::list < models::material_shared > shared;
		stock::list < given_look > givens;
		stock::lookup given_places;
		int32_t given_next = 0;
		wind_state wind;
		double origin [ 3 ] = { };
		stock::list < paint_slot > paints;
		stock::list < liquid_look > liquids;
		stock::list < uint8_t > paint_bytes;
		uint64_t paint_versions = 0;
		int32_t painting = -1;
		gpu::buffer plain_values;
		gpu::buffer thin_values;
		gpu::buffer card_values;
		int32_t thin = -1;
		int32_t material_bindings [ MESH_MATERIAL_PICTURES ] = { };
		int32_t picture_filter_binding = 0;
		int32_t values_binding = 0;
		int32_t lamp_binding = 0;
		int32_t shadow_binding = 0;
		int32_t shadow_filter_binding = 0;
		int32_t draws = 0;
		int64_t triangles = 0;
		detail_settings detail;
		float finer = 0.0f;
		detail_view details;
		repeat_state repeats;
		cull_rules rules;
		eclipse_state eclipse;
		eclipse_view* eclipsed = nullptr;
		shroud hides;
		stock::list < bool > walls;
		stock::list < int32_t > wall_items;
		notes said;
		stock::text problem;

	};

	void meshes_source ( stock::writer& into, const char* met = meeting_plain_source );

	void meshes_source_shared ( stock::writer& into, const char* met );

	bool meshes_program_begin ( mesh_drawer& drawer );

	void meshes_looks_begin ( mesh_drawer& drawer, gpu::format color, gpu::format depth );

	void meshes_slant ( mesh_drawer& drawer, int32_t most );

	gpu::sampler meshes_filter ( const mesh_drawer& drawer, stock::name picture, bool clamps, bool casters_only );

	void meshes_fewer ( mesh_drawer& drawer, const int32_t* fewer );

	int32_t meshes_fewer_levels ( int32_t width, int32_t height, int32_t levels, int32_t fewer );

	bool meshes_pictures_begin ( mesh_drawer& drawer );

	bool meshes_solids_begin ( mesh_drawer& drawer );

	bool meshes_begin ( mesh_drawer& drawer, gpu::device on, gpu::format color, gpu::format depth, int32_t samples = 1 );

	bool meshes_samples ( mesh_drawer& drawer, int32_t samples );

	void meshes_end ( mesh_drawer& drawer );

	bool meshes_fill ( mesh_drawer& drawer, gpu::commands list );

	bool meshes_sky_draw ( mesh_drawer& drawer, gpu::commands list, const float* view_projection, const float* eye, float pixels_high, const mesh_light& light );

	void meshes_constants ( const float* view_projection, const float* eye, const mesh_light& light, float* out );

	bool meshes_lamps_write ( mesh_drawer& drawer, const float* view_projection, const float* eye, const mesh_light& light, int64_t& offset, float& shade );

	bool meshes_standing_draw ( mesh_drawer& drawer, gpu::commands list, const float* eye, float pixels_high, const mesh_light& light, const solid_batch& standing, gpu::bind_set lamps, const float* constants );

	bool meshes_backdrop_draw ( mesh_drawer& drawer, gpu::commands list, const float* view_projection, const float* eye, float pixels_high, const mesh_light& light );

	bool meshes_draw ( mesh_drawer& drawer, gpu::commands list, const float* view_projection, const float* eye, float pixels_high, const mesh_light& light, const solid_batch* standing, const mesh_item* items, int32_t count );

	const mesh_model_slot* meshes_wall ( const mesh_drawer& drawer, const mesh_item& item );

	void meshes_shroud ( mesh_drawer& drawer, const float* view_projection, const float* eye, const mesh_light& light, const solid_batch* standing, const mesh_item* items, int32_t count );

	bool meshes_bodies_draw ( mesh_drawer& drawer, gpu::commands list, const float* view_projection, const float* eye, float pixels_high, const mesh_light& light, const solid_batch* standing, const mesh_item* items, int32_t count );

	bool meshes_draw_solids ( mesh_drawer& drawer, gpu::commands list, const mesh_item* items, int32_t count, bool casters_only );

	bool meshes_lines_begin ( mesh_drawer& drawer, gpu::device on, gpu::format color, gpu::format depth );

	bool meshes_draw_lines ( mesh_drawer& drawer, gpu::commands list, const float* view_projection, const mesh_line* lines, int32_t count );

	bool meshes_solid_here ( const mesh_drawer& drawer, const mesh_item& item, bool casters_only );

	int32_t meshes_instances_write ( mesh_drawer& drawer, const mesh_item* items, int32_t count, bool casters_only, int32_t* firsts, int32_t* counts, int64_t& offset );

	int32_t meshes_file ( mesh_drawer& drawer, stock::name path, bool passing = false );

	void meshes_follow ( mesh_drawer& drawer );

	void meshes_file_make ( mesh_drawer& drawer, mesh_model_slot& made );

	void meshes_file_fill ( mesh_drawer& drawer, mesh_model_slot& made );

	void meshes_file_drop ( mesh_drawer& drawer, mesh_model_slot& one );

	int32_t meshes_file_spare ( const mesh_drawer& drawer );

	int32_t meshes_reload ( mesh_drawer& drawer, const stock::text& path );

	int32_t meshes_file_find ( const mesh_drawer& drawer, stock::name path );

	bool meshes_files_upload ( mesh_drawer& drawer, gpu::commands list );

	float meshes_cut ( const mesh_item& of, float cutout );

	mesh_instance meshes_instance ( const mesh_item& from );

	bool meshes_apart ( const mesh_item& item );

	bool meshes_carded ( const mesh_drawer& drawer, const mesh_item& item, bool casters_only );

	bool meshes_paint ( mesh_drawer& drawer, gpu::commands list, const mesh_item& item );

	bool meshes_file_here ( const mesh_drawer& drawer, const mesh_item& item, bool casters_only, int32_t blend, int32_t& slot );

	bool meshes_part_look ( mesh_drawer& drawer, const mesh_model_slot& file, const models::model_part& part, const mesh_item& item, bool casters_only, mesh_part_look& out );

	bool meshes_part_paint ( mesh_drawer& drawer, gpu::commands list, const mesh_item& item, int32_t thin );

	bool meshes_draw_files ( mesh_drawer& drawer, gpu::commands list, const mesh_item* items, int32_t count, bool casters_only, int32_t blend );

	void meshes_pass_items ( mesh_drawer& drawer, int64_t offset, gpu::texture behind, gpu::bind_item* items );

	gpu::bind_set meshes_lamp_set ( mesh_drawer& drawer, int64_t offset, gpu::texture behind );

	gpu::bind_set meshes_material_set ( mesh_drawer& drawer, const gpu::texture* pictures, gpu::buffer values, gpu::sampler filter, int32_t paint = -1 );

	models::material meshes_thin_look ( );

	int32_t meshes_thin ( mesh_drawer& drawer );

	gpu::bind_set meshes_plain_set ( mesh_drawer& drawer, bool casters_only );

	void meshes_part_pictures ( const mesh_drawer& drawer, const mesh_model_slot& file, const models::model_part& part, gpu::texture* out );

	gpu::texture meshes_file_picture ( const mesh_model_slot& file, int32_t index, gpu::texture fallback );

	void meshes_file_flesh ( mesh_drawer& drawer, mesh_model_slot& made );

	void meshes_file_pose ( const mesh_model_slot& file, const mesh_item& item, stock::list < stock::matrix4 >& deltas );

	const models::model_clip* meshes_file_clip ( const mesh_model_slot& file, const mesh_item& item, float& time );

	void meshes_file_weights ( const mesh_model_slot& file, const mesh_item& item, stock::list < float >& out );

	uint64_t meshes_pose_key ( const mesh_item& item );

	bool meshes_part_drawn ( const mesh_item& item, const models::model_part& part );

	bool meshes_item_points ( mesh_drawer& drawer, int32_t slot, const mesh_item& item, bool bound, gpu::buffer& buffer, int64_t& offset );

	bool meshes_body_unseen ( const mesh_drawer& drawer, const mesh_model_slot& file, const mesh_item& item, const stock::list < stock::matrix4 >& deltas );

	float meshes_skinned_allowed ( const mesh_drawer& drawer, const mesh_model_slot& file, const mesh_item& item );

	bool meshes_draw_skinned ( mesh_drawer& drawer, gpu::commands list, const float* constants, int32_t constants_size, gpu::bind_set lamps, const mesh_item* items, int32_t count, bool casters_only, int32_t blend );

	void meshes_point_write ( const models::model_vertex& vertex, float* out );

	int32_t meshes_picture_file ( mesh_drawer& drawer, stock::name path, bool shown = true, models::material_packing how = models::material_packing::PLAIN, bool fixed = true );

	bool meshes_picture_used ( const mesh_drawer& drawer, stock::name path );

	bool meshes_live_wanted ( const mesh_drawer& drawer, stock::name path, uint64_t version );

	void meshes_live ( mesh_drawer& drawer, stock::name path, int32_t width, int32_t height, const stock::list < stock::list < uint8_t > >& levels, uint64_t version );

	void meshes_live_pieces ( mesh_drawer& drawer, stock::name path, int32_t width, int32_t height, int32_t levels, const stock::list < live_piece >& pieces, uint64_t version );

	bool meshes_live_texture ( mesh_drawer& drawer, mesh_picture_slot& one );

	bool meshes_live_upload ( mesh_drawer& drawer, gpu::commands list, mesh_picture_slot& one );

	gpu::texture meshes_picture_found ( const mesh_drawer& drawer, stock::name path, bool shown = true );

	stock::text meshes_path ( const mesh_drawer& drawer, const stock::text& given );

	bool meshes_pictures_upload ( mesh_drawer& drawer, gpu::commands list );

	bool meshes_picture_here ( const mesh_drawer& drawer, const mesh_item& item, bool casters_only );

	bool meshes_draw_pictures ( mesh_drawer& drawer, gpu::commands list, const mesh_item* items, int32_t count, bool casters_only );

	gpu::bind_set meshes_item_set ( mesh_drawer& drawer, const mesh_item& item, bool casters_only );

	bool meshes_draw_blended ( mesh_drawer& drawer, gpu::commands list, const float* constants, int64_t lamp_offset, const float* eye, const double* origin, const solid_batch* standing, const mesh_item* items, int32_t count );

	bool meshes_draw_alike ( const mesh_item& a, const mesh_item& b );

	void meshes_blended_kept ( mesh_drawer& drawer, const double* origin, const solid_batch& standing );

	bool meshes_layer_before ( const mesh_layer& a, const mesh_layer& b );

	int32_t meshes_stage ( const mesh_drawer& drawer, const mesh_item& item );

	bool meshes_draw_layers ( mesh_drawer& drawer, gpu::commands list, const float* constants, int64_t lamp_offset, gpu::buffer instances, int64_t offset, int32_t from, int32_t end );

	void meshes_blended_order ( mesh_drawer& drawer, const float* eye, const double* origin, const solid_batch* standing, const mesh_item* items, int32_t count );

	bool meshes_parts_show ( const stock::list < models::model_part >& parts, int32_t image );

	float meshes_parts_cut ( const stock::list < models::model_part >& parts, int32_t image );

	gpu::texture meshes_picture ( mesh_drawer& drawer, gpu::commands list, const models::model_image& image, bool shown, models::material_packing how, stock::text& packing, int32_t fewer, image::picture* ready = nullptr, float cut = 0.0f );

	gpu::texture meshes_picture_send ( mesh_drawer& drawer, gpu::commands list, gpu::format pixels, int32_t width, int32_t height, const stock::list < const uint8_t* >& levels, int32_t fewer );

	gpu::texture meshes_picture_packed ( mesh_drawer& drawer, gpu::commands list, const packed_picture& packed, int32_t fewer );

	void meshes_picture_drop ( mesh_drawer& drawer, gpu::texture& which );

	void meshes_picture_take ( mesh_drawer& drawer, gpu::commands list, stock::text& packing, gpu::texture& texture, int32_t fewer );

	void meshes_packs_take ( mesh_drawer& drawer, gpu::commands list );

	gpu::texture meshes_picture_plain ( mesh_drawer& drawer, gpu::commands list, const image::picture& plain, int32_t fewer = 0, float cut = 0.0f );

	float meshes_layers ( uint32_t mask );

	float meshes_lit ( const mesh_item& item );

	float meshes_lamp_tiles ( const mesh_lamp& lamp );

	void meshes_lamp_write ( const mesh_lamp& lamp, float* out );

	void meshes_ring_write ( const mesh_light& light, int32_t ring, float* matrix, float* knobs );

	void meshes_rings_head ( const mesh_light& light, float* out );

	void meshes_light_head ( const mesh_light& light, float* out );

	void meshes_lamp_sets_drop ( mesh_drawer& drawer );

}