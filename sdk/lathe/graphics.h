#pragma once

#include "basics.h"
#include "placement.h"
#include "assets.h"

namespace lathe {

	struct shape_2d {

		uint32_t kind = SHAPE_2D_BOX;
		vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };

	};

	struct camera_2d {

		float height = 10.0f;
		vector4 background = { 0.0f, 0.0f, 0.0f, 0.0f };
		float pixels = 0.0f;
		vector4 view = { 0.0f, 0.0f, 1.0f, 1.0f };
		bool coarse = false;
		bool spare [ 3 ] = { };

	};

	struct follow_2d {

		entity target;
		vector2 offset;
		vector2 box;
		float ahead = 0.0f;
		float settle = 0.3f;
		float leap = 0.0f;
		float passed = 1.0f;
		vector2 drift;
		vector2 seen;
		entity rooms [ LATHE_FOLLOW_ROOMS ];
		float shares [ LATHE_FOLLOW_ROOMS ] = { 0.0f, 0.0f, 0.0f, 0.0f };
		uint32_t held = 0;
		uint32_t spare = 0;

	};

	struct room_2d {

		vector2 size = { 1.0f, 1.0f };
		float ease = 0.5f;

	};

	struct gather_2d {

		uint32_t group = 0;
		float edge = 1.0f;
		float least = 10.0f;
		float most = 40.0f;
		float settle = 0.5f;
		vector2 span;
		vector2 before;
		uint32_t held = 0;

	};

	struct gathered_2d {

		uint32_t group = 0;
		vector2 size = { 1.0f, 1.0f };

	};

	struct parallax_2d {

		vector2 share = { 0.5f, 0.5f };
		vector2 from;

	};

	struct shot {

		int32_t rank = 0;
		float ease = 1.0f;
		bool live = false;
		bool spare [ 3 ] = { };
		float share = 0.0f;
		float passed = 0.0f;

	};

	struct parting {

		entity other;
		entity first;
		entity second;
		float near = 8.0f;
		float far = 12.0f;
		float settle = 0.3f;
		bool stacked = false;
		bool spare [ 3 ] = { };
		float line = 0.0f;
		uint32_t held = 0;

	};

	struct shake {

		vector3 reach = { 0.5f, 0.5f, 0.0f };
		float turn = 0.0f;
		float speed = 12.0f;
		float fade = 1.5f;
		float amount = 0.0f;

	};

	struct jolt {

		vector3 at;
		float strength = 0.5f;
		float radius = 0.0f;

	};

	enum mesh_3d_shape : uint32_t {

		MESH_3D_CUBE = 0,
		MESH_3D_SPHERE = 1,
		MESH_3D_PLANE = 2,
		MESH_3D_CYLINDER = 3,
		MESH_3D_CONE = 4,
		MESH_3D_CAPSULE = 5,
		MESH_3D_TORUS = 6,
		MESH_3D_CARD = 7

	};

	struct mesh_3d {

		uint32_t shape = MESH_3D_CUBE;
		vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };
		float metal = 0.0f;
		float rough = 0.5f;

	};

	struct camera_3d {

		float field_y = 60.0f;
		float near = 0.1f;
		float far = 1000.0f;
		vector4 background = { 0.09f, 0.1f, 0.12f, 1.0f };
		float height = 0.0f;
		vector2 shift = { 0.0f, 0.0f };
		vector4 view = { 0.0f, 0.0f, 1.0f, 1.0f };

	};

	enum light_3d_kind : uint32_t {

		LIGHT_3D_SUN = 0,
		LIGHT_3D_POINT = 1,
		LIGHT_3D_SPOT = 2,
		LIGHT_3D_AREA = 3

	};

	enum light_3d_shape : uint32_t {

		LIGHT_3D_RECTANGLE = 0,
		LIGHT_3D_DISC = 1,
		LIGHT_3D_TUBE = 2,
		LIGHT_3D_BALL = 3

	};

	enum light_3d_unit : uint32_t {

		LIGHT_3D_PLAIN = 0,
		LIGHT_3D_LUMENS = 1,
		LIGHT_3D_CANDELAS = 2,
		LIGHT_3D_LUX = 3,
		LIGHT_3D_NITS = 4

	};

	enum post_3d_see_through : uint32_t {

		POST_3D_SORTED,
		POST_3D_MIXED

	};

	enum post_3d_anti_aliasing : uint32_t {

		POST_3D_ALIASED = 0,
		POST_3D_SAMPLES_2 = 1,
		POST_3D_SAMPLES_4 = 2,
		POST_3D_SAMPLES_8 = 3,
		POST_3D_SUPERSAMPLE = 4,
		POST_3D_TEMPORAL = 5

	};

	enum post_3d_tone : uint32_t {

		POST_3D_NONE = 0,
		POST_3D_NEUTRAL = 1,
		POST_3D_FILMIC = 2,
		POST_3D_TRUE_HUE = 3

	};

	struct photo_3d {

		float aperture = 4.0f;
		float shutter = 60.0f;
		float iso = 100.0f;

	};

	struct exposure_3d {

		bool automatic = true;
		bool spare [ 3 ] = { };
		float least = -4.0f;
		float most = 4.0f;
		float low_share = 0.1f;
		float high_share = 0.9f;
		float brighten = 1.0f;
		float darken = 3.0f;
		float shadows = 0.0f;
		float highlights = 0.0f;
		float dim = 0.0f;
		float bright = 0.0f;
		float span = 6.0f;

	};

	struct view {

		int32_t width = 0;
		int32_t height = 0;
		float blend = 0.0f;
		uint32_t spare = 0;
		double time = 0.0;

	};

	struct shape {

		shape_kind kind = shape_kind::BOX;
		float center [ 2 ] = { 0.0f, 0.0f };
		float size [ 2 ] = { 1.0f, 1.0f };
		float angle = 0.0f;
		float radius = 0.0f;
		float outline = 0.0f;
		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		shape_fill fill = shape_fill::SOLID;
		float second [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		float gradient [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };

	};

	struct text {

		uint32_t slot = 0;
		uint32_t generation = 0;

	};

	struct nested_scene {

		text file;

	};

	struct scene_region {

		text scene;
		vector3 size = { 64.0f, 64.0f, 64.0f };
		float ahead = 32.0f;
		float slack = 16.0f;
		int32_t pace = 100;

	};

	struct scene_visitor { };

	struct scene_note {

		text words;
		vector4 color = { 1.0f, 0.78f, 0.24f, 1.0f };
		text author;
		bool done = false;
		bool spare [ 7 ] = { };

	};

	struct post_3d {

		float exposure = 0.0f;
		uint32_t tone = POST_3D_NEUTRAL;
		float bloom = 0.3f;
		float bloom_threshold = 1.0f;
		float vignette = 0.0f;
		float saturation = 1.0f;
		float contrast = 1.0f;
		uint32_t anti_aliasing = POST_3D_SAMPLES_4;
		float smoothing = 1.0f;
		float sharpness = 0.0f;
		float bloom_spread = 0.5f;
		vector4 bloom_color = { 1.0f, 1.0f, 1.0f, 1.0f };
		float dirt_strength = 1.0f;
		text dirt;
		float grain = 0.0f;
		float grain_size = 1.0f;
		uint32_t see_through = POST_3D_SORTED;
		float bloom_shape_size = 1.0f;
		text bloom_shape;

	};

	enum filter_3d_stage : uint32_t {

		FILTER_3D_PICTURE,
		FILTER_3D_LIGHT

	};

	struct filter_3d {

		text file;
		text picture;
		vector4 own;
		float share = 1.0f;
		int32_t order = 0;
		uint32_t stage = FILTER_3D_PICTURE;
		uint32_t spare = 0;

	};

	enum pass_3d_stage : uint32_t {

		PASS_3D_PICTURE,
		PASS_3D_LIGHT,
		PASS_3D_SOLID,
		PASS_3D_SHOWN

	};

	struct pass_3d {

		text file;
		text picture;
		text first;
		text second;
		text third;
		text writes;
		vector4 own;
		float size = 1.0f;
		int32_t order = 0;
		uint32_t stage = PASS_3D_PICTURE;
		bool keep = false;
		bool spare [ 3 ] = { };

	};

	struct camera_picture {

		text name;
		int32_t width = 512;
		int32_t height = 512;

	};

	struct live_picture {

		text name;
		text file;
		vector4 own;
		int32_t width = 256;
		int32_t height = 256;
		float rate = 60.0f;
		uint32_t spare = 0;

	};

	struct live_buffer {

		text name;
		text file;
		vector4 own;
		int32_t rows = 1024;
		float rate = 60.0f;
		buffer < vector4 > given;

	};

	struct flare_3d {

		float strength = 1.0f;
		float size = 1.0f;
		vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };
		uint32_t ghosts = 5;
		float spread = 1.0f;
		float halo = 0.2f;
		float streak = 0.4f;
		float turn = 0.0f;
		float fringe = 0.5f;
		float near = 0.3f;
		float threshold = 1.0f;

	};

	struct mark_3d {

		uint32_t number = 1;
		uint32_t spare = 0;

	};

	struct order_3d {

		int32_t order = 0;
		int32_t spare = 0;

	};

	struct material_3d {

		text file;
		vector4 own;

	};

	struct materials_3d {

		text name_1;
		text file_1;
		text name_2;
		text file_2;
		text name_3;
		text file_3;
		text name_4;
		text file_4;
		text name_5;
		text file_5;
		text name_6;
		text file_6;
		text name_7;
		text file_7;
		text name_8;
		text file_8;

	};

	struct values_3d {

		text name_1;
		vector4 value_1;
		text name_2;
		vector4 value_2;
		text name_3;
		vector4 value_3;
		text name_4;
		vector4 value_4;

	};

	struct shared_value {

		text name;
		vector4 value;

	};

	struct crease_3d {

		float strength = 1.0f;
		float reach = 0.5f;
		float bounce = 0.0f;
		float rays_reach = 0.0f;

	};

	struct mirror_3d {

		float strength = 1.0f;
		float reach = 20.0f;
		float thick = 0.3f;
		float rough = 0.5f;
		float rays = 1.0f;
		float rays_reach = 300.0f;
		float rays_rough = 0.4f;
		uint32_t spare = 0;

	};

	struct spill_3d {

		float strength = 1.0f;
		float rays = 0.5f;
		float reach = 300.0f;
		uint32_t spare = 0;

	};

	struct focus_3d {

		entity target;
		float distance = 10.0f;
		float blur = 1.0f;
		float most = 0.03f;
		int32_t blades = 0;
		uint32_t lens_samples = 0;
		uint32_t spare = 0;

	};

	struct motion_3d {

		float blur = 1.0f;
		float camera = 1.0f;
		float most = 0.04f;
		uint32_t steps = 16;

	};

	struct detail_3d {

		float error = 1.0f;
		float fade = 0.25f;
		bool hide = true;
		bool spare [ 3 ] = { };

	};

	enum quality_3d_level : uint32_t {

		QUALITY_3D_LOW = 0,
		QUALITY_3D_MEDIUM = 1,
		QUALITY_3D_HIGH = 2,
		QUALITY_3D_OWN = 3,
		QUALITY_3D_DEVICE = 4

	};

	enum quality_3d_materials : uint32_t {

		QUALITY_3D_MATERIALS_LOW = 0,
		QUALITY_3D_MATERIALS_MEDIUM = 1,
		QUALITY_3D_MATERIALS_HIGH = 2

	};

	struct quality_3d {

		uint32_t level = QUALITY_3D_HIGH;
		float scale = 1.0f;
		uint32_t samples = POST_3D_SUPERSAMPLE;
		float shadows = 1.0f;
		float detail = 1.0f;
		uint32_t materials = QUALITY_3D_MATERIALS_HIGH;
		bool creases = true;
		bool mirrors = true;
		bool focus = true;
		bool motion = true;
		float rays = 1.0f;
		int32_t slanted = 16;
		int32_t halve_world = 0;
		int32_t halve_character = 0;
		int32_t halve_weapon = 0;
		int32_t halve_effect = 0;

	};

	enum quality_for_card : uint32_t {

		QUALITY_FOR_ANY = 0,
		QUALITY_FOR_SHARED = 1,
		QUALITY_FOR_OWN = 2

	};

	enum quality_for_system : uint32_t {

		QUALITY_FOR_EVERY = 0,
		QUALITY_FOR_WINDOWS = 1,
		QUALITY_FOR_LINUX = 2,
		QUALITY_FOR_MAC = 3

	};

	struct quality_for {

		uint32_t card = QUALITY_FOR_ANY;
		uint32_t system = QUALITY_FOR_EVERY;
		text name;
		float memory_least = 0.0f;
		float memory_most = 0.0f;

	};

	enum zone_3d_shape : uint32_t {

		ZONE_3D_BOX = 0,
		ZONE_3D_BALL = 1,
		ZONE_3D_EVERYWHERE = 2

	};

	struct zone_3d {

		uint32_t shape = ZONE_3D_BOX;
		vector3 size = { 4.0f, 4.0f, 4.0f };
		float soft = 1.0f;
		float share = 1.0f;
		int32_t order = 0;

	};

	struct resolution_3d {

		float scale = 1.0f;
		float least = 0.5f;
		float rate = 0.0f;
		float sharp = 0.25f;

	};

	struct lens_3d {

		float bend = 0.0f;
		float wide = 0.0f;
		float fringe = 0.0f;

	};

	struct light_3d {

		uint32_t kind = LIGHT_3D_SUN;
		vector4 color = { 1.0f, 0.97f, 0.92f, 1.0f };
		float intensity = 1.0f;
		uint32_t unit = LIGHT_3D_PLAIN;
		float kelvin = 0.0f;
		float range = 10.0f;
		float cone = 45.0f;
		float inner = 30.0f;
		bool shadows = true;
		bool traced = false;
		bool spare [ 2 ] = { };
		float shadow_reach = 270.0f;
		uint32_t rings = 4;
		float ring_step = 3.0f;
		float ring_blend = 0.15f;
		uint32_t ring_size = 1024;
		float contact = 0.0f;
		vector2 size = { 1.0f, 1.0f };
		uint32_t layers = 65535;
		uint32_t shape = LIGHT_3D_RECTANGLE;
		float wide = 0.0f;
		uint32_t casters = 65535;
		text shade;

	};

	struct grading_3d {

		float temperature = 6500.0f;
		float tint = 0.0f;
		vector3 red = { 1.0f, 0.0f, 0.0f };
		vector3 green = { 0.0f, 1.0f, 0.0f };
		vector3 blue = { 0.0f, 0.0f, 1.0f };
		vector3 lift;
		vector3 gamma = { 1.0f, 1.0f, 1.0f };
		vector3 gain = { 1.0f, 1.0f, 1.0f };
		vector4 dark = { 0.5f, 0.5f, 0.5f, 1.0f };
		vector4 bright = { 0.5f, 0.5f, 0.5f, 1.0f };
		float balance = 0.0f;
		float table_share = 1.0f;
		text table;

	};

	struct hues_3d {

		vector3 red = { 0.0f, 1.0f, 1.0f };
		vector3 yellow = { 0.0f, 1.0f, 1.0f };
		vector3 green = { 0.0f, 1.0f, 1.0f };
		vector3 cyan = { 0.0f, 1.0f, 1.0f };
		vector3 blue = { 0.0f, 1.0f, 1.0f };
		vector3 magenta = { 0.0f, 1.0f, 1.0f };

	};

	struct atmosphere_3d {

		float blue = 1.0f;
		float haze = 1.0f;
		float ozone = 1.0f;
		float height = 0.0f;
		bool tint = true;
		bool spare [ 7 ] = { };

	};

	struct day_3d {

		int32_t year = 2026;
		int32_t month = 6;
		int32_t day = 21;
		float hour = 12.0f;
		float zone = 0.0f;
		float latitude = 40.0f;
		float longitude = 0.0f;
		float north = 0.0f;
		float pace = 0.0f;
		float moonlight = 0.02f;
		float moon_size = 0.52f;
		float stars = 1.0f;

	};

	struct sky_3d {

		vector4 top = { 0.22f, 0.4f, 0.75f, 1.0f };
		vector4 horizon = { 0.65f, 0.74f, 0.85f, 1.0f };
		vector4 ground = { 0.25f, 0.23f, 0.21f, 1.0f };
		float intensity = 1.0f;
		float sun_size = 1.0f;
		float light = 0.5f;
		float turn = 0.0f;
		bool nits = false;
		bool spare [ 7 ] = { };
		text picture;

	};

	enum sprite_3d_facing : uint32_t {

		SPRITE_3D_FLAT = 0,
		SPRITE_3D_CAMERA = 1,
		SPRITE_3D_UPRIGHT = 2

	};

	struct sprite_3d {

		text picture;
		vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };
		vector2 size = { 1.0f, 1.0f };
		vector2 pivot = { 0.5f, 0.0f };
		uint32_t facing = SPRITE_3D_FLAT;
		float cutout = 0.5f;
		bool shadows = true;
		bool smooth = true;
		bool spare [ 6 ] = { };

	};

	struct sprite_2d {

		text picture;
		vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };
		vector2 size = { 1.0f, 1.0f };
		vector2 pivot = { 0.5f, 0.5f };
		uint32_t frame = 0;
		uint32_t columns = 1;
		uint32_t rows = 1;
		bool flip_x = false;
		bool flip_y = false;
		bool smooth = false;
		bool spare = false;
		text normals;

	};

	enum stretch_2d_fill : uint32_t {

		STRETCH_2D_STRETCH = 0,
		STRETCH_2D_REPEAT = 1,
		STRETCH_2D_WHOLE = 2

	};

	struct stretch_2d {

		vector4 cut = { 0.25f, 0.25f, 0.25f, 0.25f };
		vector2 art = { 1.0f, 1.0f };
		uint32_t fill = STRETCH_2D_STRETCH;
		bool hollow = false;
		bool spare [ 3 ] = { };

	};

	struct order_2d {

		int32_t layer = 0;
		vector2 axis;
		vector2 foot;
		bool together = false;
		bool spare [ 3 ] = { };

	};

	struct stencil_2d {

		float edge = 0.0f;
		bool shown = false;
		bool spare [ 3 ] = { };

	};

	struct cut_2d {

		entity by;
		bool outside = false;
		bool trims = false;
		bool spare [ 6 ] = { };

	};

	struct material_2d {

		text file;
		vector4 own;

	};

	enum grid_2d_kind : uint32_t {

		GRID_2D_SQUARE = 0,
		GRID_2D_DIAMOND = 1,
		GRID_2D_HEX_ROWS = 2,
		GRID_2D_HEX_COLUMNS = 3

	};

	enum light_2d_kind : uint32_t {

		LIGHT_2D_POINT = 0,
		LIGHT_2D_GLOBAL = 1,
		LIGHT_2D_SPOT = 2,
		LIGHT_2D_AREA = 3,
		LIGHT_2D_SUN = 4

	};

	struct light_2d {

		uint32_t kind = LIGHT_2D_POINT;
		vector4 color = { 1.0f, 0.86f, 0.62f, 1.0f };
		float intensity = 1.0f;
		float radius = 4.0f;
		bool shadows = false;
		bool spare [ 3 ] = { };
		float height = 1.0f;
		float soft = 0.0f;
		float cone = 60.0f;
		float inner = 40.0f;
		vector2 size = { 2.0f, 0.5f };
		text picture;
		text code;
		vector4 own = { 0.0f, 0.0f, 0.0f, 0.0f };

	};

	enum shadow_2d_source : uint32_t {

		SHADOW_2D_SPRITE = 0,
		SHADOW_2D_COLLIDER = 1,
		SHADOW_2D_NONE = 2

	};

	struct shadow_2d {

		uint32_t from = SHADOW_2D_SPRITE;
		float tolerance = 1.0f;

	};

	struct glow_2d {

		vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };
		float intensity = 1.0f;
		float bounce = 0.6f;

	};

	struct flood_2d {

		float strength = 1.0f;
		vector4 sky = { 0.0f, 0.0f, 0.0f, 1.0f };
		float depth = 0.4f;
		uint32_t pixels = 2;
		uint32_t bounces = 2;

	};

	struct flipbook {

		uint32_t first = 0;
		uint32_t count = 1;
		float rate = 12.0f;
		float time = 0.0f;
		bool loop = true;
		bool playing = true;
		bool spare [ 2 ] = { };

	};

	enum cels_2d_cell : uint32_t {

		CELS_2D_CLIPS = 0xffffffffu

	};

	struct cels_2d {

		text sheet;
		text first;
		text wears;
		uint32_t clip = 0;
		uint32_t look = 0;
		float time = 0.0f;
		float speed = 1.0f;
		bool playing = true;
		bool spare [ 3 ] = { };
		uint32_t cell = 0;
		uint32_t leaving = 0;
		float left = 0.0f;
		float blend = 0.0f;
		float passed = 0.0f;
		text shows;

		void show ( const char* name ) {

			cell = event_key ( name );
			blend = 0.0f;

		}

		void play ( const char* name, float over = 0.0f ) {

			cell = CELS_2D_CLIPS;
			leaving = clip;
			left = time;
			blend = over;
			passed = 0.0f;
			clip = event_key ( name );
			time = 0.0f;
			playing = true;

		}

		void keep ( const char* name, float over = 0.0f ) {

			if ( !is ( name ) )
				play ( name, over );

		}

		void wear ( const char* name ) {

			look = event_key ( name );

		}

		bool is ( const char* name ) const {

			return clip == event_key ( name ) && ( cell == 0 || cell == CELS_2D_CLIPS );

		}

	};

	struct peg_2d {

		text point;
		bool turns = true;
		bool mirrors = true;
		bool spare [ 6 ] = { };

	};

	struct cels_event_2d {

		entity who;
		uint32_t clip = 0;
		uint32_t key = 0;
		float time = 0.0f;
		bool ended = false;
		bool spare [ 3 ] = { };

	};

	enum particles_3d_blend : uint32_t {

		PARTICLES_3D_ALPHA = 0,
		PARTICLES_3D_ADD = 1

	};

	struct gradient {

		uint32_t keys = 0;
		float at [ 8 ] = { };
		vector4 colors [ 8 ] = { };

	};

	struct curve {

		uint32_t keys = 0;
		float at [ 8 ] = { };
		float level [ 8 ] = { };

	};

	struct kick {

		curve across = { 1 };
		curve up = { 4, { 0.0f, 0.15f, 0.5f, 1.0f }, { 0.0f, 1.0f, -0.25f, 0.0f } };
		curve forward = { 1 };
		curve tilt = { 1 };
		curve swing = { 1 };
		curve roll = { 1 };
		float reach = 0.3f;
		float turn = 0.05f;
		float lasts = 0.4f;
		float strength = 0.0f;
		float age = 0.0f;
		vector3 moved;
		vector3 turned;

	};

	struct particles_3d {

		text picture;
		vector4 start = { 1.0f, 1.0f, 1.0f, 1.0f };
		vector4 end = { 1.0f, 1.0f, 1.0f, 0.0f };
		float size_start = 0.3f;
		float size_end = 0.1f;
		float rate = 20.0f;
		float life = 2.0f;
		float speed = 2.0f;
		float spread = 25.0f;
		float gravity = 1.0f;
		uint32_t blend = PARTICLES_3D_ADD;
		uint32_t most = 500;
		bool playing = true;
		bool padding [ 3 ] = { };
		gradient color_over_life;
		float wind = 0.0f;

	};

	struct film {

		text file;
		text screen;
		text bus;
		double time = 0.0;
		double length = 0.0;
		float speed = 1.0f;
		float volume = 1.0f;
		bool playing = true;
		bool loop = false;
		bool ended = false;
		bool spare [ 5 ] = { };

	};

	struct shaped_3d {

		vector4 color = { 0.8f, 0.8f, 0.8f, 1.0f };
		float metal = 0.0f;
		float rough = 0.5f;
		bool shadows = true;
		bool smooth = true;
		bool spare [ 6 ] = { };
		buffer < vector3 > points;
		buffer < vector3 > normals;
		buffer < vector2 > across;
		buffer < uint32_t > corners;

	};

	struct line_3d {

		vector4 color = { 0.8f, 0.8f, 0.8f, 1.0f };
		float radius = 0.02f;
		float sag = 0.0f;
		float repeat = 0.0f;
		float metal = 0.0f;
		float rough = 0.5f;
		uint32_t sides = 12;
		bool closed = false;
		bool smooth = false;
		bool shadows = true;
		bool spare [ 5 ] = { };
		buffer < vector3 > points;

	};

	struct trail_3d {

		vector4 color = { 1.0f, 1.0f, 1.0f, 0.8f };
		vector4 end_color = { 1.0f, 1.0f, 1.0f, 0.0f };
		float width = 0.2f;
		float end_width = 0.0f;
		float seconds = 1.0f;
		float step = 0.1f;
		float bright = 1.0f;
		bool on = true;
		bool add = false;
		bool spare [ 2 ] = { };
		text picture;
		buffer < uint8_t > state;

	};

	struct tile_map_2d {

		text picture;
		buffer < uint16_t > cells;
		vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };
		vector2 cell = { 1.0f, 1.0f };
		uint32_t columns = 1;
		uint32_t rows = 1;
		uint32_t width = 16;
		uint32_t height = 16;
		bool smooth = false;
		bool solid = false;
		bool joined = false;
		bool placed = false;
		uint32_t layer = 0;
		text rules;
		vector2 art;
		uint32_t grid = GRID_2D_SQUARE;
		uint32_t spare_end = 0;

	};

	struct tile_object_2d {

		entity map;
		int32_t x = 0;
		int32_t y = 0;
		uint32_t tile = 0;
		uint32_t spare = 0;

	};

	struct lay_2d {

		entity map;
		int32_t x = 0;
		int32_t y = 0;
		uint32_t tile = 0;
		uint32_t width = 1;
		uint32_t height = 1;
		uint32_t spare = 0;

	};

	struct grains_2d {

		text kinds;
		buffer < uint8_t > start;
		buffer < uint8_t > cells;
		uint32_t width = 256;
		uint32_t height = 144;
		float pixels = 16.0f;
		float rate = 60.0f;
		float waited = 0.0f;
		uint32_t spare = 0;

	};

	struct pour_2d {

		entity into;
		vector2 at;
		float radius = 0.0f;
		uint32_t kind = 0;
		bool over = false;
		bool spare [ 7 ] = { };

	};

	struct flatten_3d {

		float turn = 0.0f;
		float step = 90.0f;
		uint32_t layers = 0xFFFFFFFFu;
		bool meshes = true;
		bool spare [ 3 ] = { };
		float height = 10.0f;
		float ease = 0.3f;
		entity follow;
		float distance = 50.0f;
		int32_t request = 0;
		float turning = 0.0f;
		float from = 0.0f;
		vector3 right = { 1.0f, 0.0f, 0.0f };
		vector3 toward = { 0.0f, 0.0f, 1.0f };
		buffer < uint8_t > contacts;

	};

	struct plane_3d {

		vector3 across = { 1.0f, 0.0f, 0.0f };
		vector3 up = { 0.0f, 1.0f, 0.0f };
		bool spin = true;
		bool spare [ 3 ] = { };

	};

	struct handover_2d {

		float leave = 0.0f;
		float reach = 0.1f;
		bool back = true;
		bool free = false;
		bool away = false;
		bool flattened = false;
		float side = 0.0f;
		vector3 normal = { 0.0f, 0.0f, 1.0f };
		uint32_t spare = 0;
		double depth = 0.0;

	};

	struct flat_3d {

		float thickness = 0.0f;
		uint32_t layers = 8;
		text relief;
		float cutout = 0.5f;
		bool shadows = true;
		bool spare [ 3 ] = { };

	};

	struct depth_3d {

		text picture;
		float near = 0.0f;
		float far = 1.0f;
		float thickness = 0.5f;
		uint32_t spare = 0;

	};

	struct pixel_3d {

		text palette;
		float pixels = 16.0f;
		uint32_t spare = 0;
		vector4 outline;

	};

	enum object_2d_shape : uint32_t {

		OBJECT_2D_RECTANGLE = 0,
		OBJECT_2D_ELLIPSE = 1,
		OBJECT_2D_POINT = 2,
		OBJECT_2D_POLYGON = 3,
		OBJECT_2D_POLYLINE = 4,
		OBJECT_2D_TILE = 5,
		OBJECT_2D_TEXT = 6

	};

	struct object_2d {

		text kind;
		text properties;
		buffer < vector2 > points;
		vector2 size;
		uint32_t shape = OBJECT_2D_RECTANGLE;
		uint32_t spare = 0;

	};

	struct view_layer {

		uint32_t layer = 0;

	};

	struct camera_layers {

		uint32_t draws = LATHE_LAYERS_ALL;

	};

	struct wind_3d {

		float strength = 1.0f;
		float gusts = 0.5f;
		float pace = 0.3f;
		float reach = 0.0f;
		float outward = 0.0f;
		float speed = 4.0f;

	};

	struct decal_3d {

		text picture;
		vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };
		vector3 size = { 1.0f, 1.0f, 0.5f };
		float metal = 0.0f;
		float rough = 0.8f;
		float turn = 75.0f;
		float soft = 0.2f;
		int32_t order = 0;

	};

	struct splats_3d {

		text file;
		vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };
		float size = 1.0f;
		float dot = 0.0f;
		float brightness = 1.0f;
		int32_t bands = 3;

	};

	struct fog_3d {

		vector4 color = { 0.7f, 0.76f, 0.82f, 1.0f };
		float density = 0.02f;
		float halves = 10.0f;
		float start = 0.0f;
		float most = 1.0f;
		float sun = 0.0f;
		float focus = 8.0f;
		float haze = 0.0f;
		float haze_spread = 0.5f;

	};

	struct light_layers {

		text layer_1;
		text layer_2;
		text layer_3;
		text layer_4;
		text layer_5;
		text layer_6;
		text layer_7;
		text layer_8;
		text layer_9;
		text layer_10;
		text layer_11;
		text layer_12;
		text layer_13;
		text layer_14;
		text layer_15;
		text layer_16;

	};

	struct cloud_3d {

		vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };
		float cover = 0.5f;
		float uneven = 0.5f;
		float density = 0.03f;
		float ragged = 0.5f;
		float height = 1500.0f;
		float thick = 1000.0f;
		float size = 2000.0f;
		float reach = 80000.0f;
		vector2 wind = { 8.0f, 0.0f };
		float shadow = 1.0f;
		uint32_t steps = 64;
		bool over = true;
		bool mirrored = true;
		bool spare [ 6 ] = { };

	};

	struct water_3d {

		vector4 color = { 0.02f, 0.2f, 0.24f, 1.0f };
		float clear = 6.0f;
		vector2 size;
		float height = 0.6f;
		float length = 24.0f;
		float direction = 0.0f;
		float spread = 0.5f;
		float steep = 0.6f;
		float ripples = 0.5f;
		float foam = 0.5f;
		float shore = 0.6f;
		float speed = 1.0f;
		uint32_t seed = 0;
		bool spare [ 4 ] = { };

	};

	struct beam_3d {

		float sun = 1.0f;
		float lamps = 1.0f;
		float forward = 0.4f;
		float reach = 80.0f;
		uint32_t steps = 32;
		uint32_t spare = 0;

	};

	enum mist_3d_shape : uint32_t {

		MIST_3D_BOX = 0,
		MIST_3D_BALL = 1

	};

	struct mist_3d {

		uint32_t shape = MIST_3D_BOX;
		vector3 size = { 4.0f, 2.0f, 4.0f };
		vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };
		float density = 0.3f;
		float soft = 0.5f;
		float uneven = 0.5f;
		float puffs = 1.5f;
		float drift = 0.2f;
		uint32_t spare = 0;

	};

	struct surround_3d {

		vector3 size = { 10.0f, 4.0f, 10.0f };
		float soft = 0.2f;
		float strength = 1.0f;
		float light = 1.0f;
		uint32_t bounces = 2;
		bool live = false;
		bool spare [ 3 ] = { };
		text picture;

	};

	struct flat_mirror_3d {

		vector2 size = { 1.0f, 1.0f };
		float strength = 1.0f;
		float away = 3.0f;
		float thick = 0.01f;
		uint32_t spare = 0;

	};

	struct bake_3d {

		text file;
		float texels = 8.0f;
		uint32_t samples = 256;
		uint32_t bounces = 6;
		uint32_t widest = 4096;
		float strength = 1.0f;
		uint32_t pages = 4;

	};

	struct baked_3d {

		float finer = 1.0f;
		int32_t slot = -1;

	};

	struct light_grid_3d {

		vector3 size = { 10.0f, 4.0f, 10.0f };
		float apart = 1.0f;

	};

	struct finish_3d {

		text paint;
		float wear = 0.0f;
		int32_t seed = 0;
		uint32_t detail = 1024;
		float sticker_rough = 0.35f;
		text sticker_1;
		vector4 place_1 = { 0.5f, 0.5f, 0.25f, 0.0f };
		text sticker_2;
		vector4 place_2 = { 0.5f, 0.5f, 0.25f, 0.0f };
		text sticker_3;
		vector4 place_3 = { 0.5f, 0.5f, 0.25f, 0.0f };
		text sticker_4;
		vector4 place_4 = { 0.5f, 0.5f, 0.25f, 0.0f };
		vector4 scrape;

	};

}