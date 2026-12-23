#pragma once

typedef __INT8_TYPE__ int8_t;
typedef __INT16_TYPE__ int16_t;
typedef __INT32_TYPE__ int32_t;
typedef long long int64_t;
typedef __UINT8_TYPE__ uint8_t;
typedef __UINT16_TYPE__ uint16_t;
typedef __UINT32_TYPE__ uint32_t;
typedef unsigned long long uint64_t;
typedef __SIZE_TYPE__ size_t;

#define LATHE_SDK_VERSION 102u
#define LATHE_QUERY_TERMS 16
#define LATHE_INPUT_EVENTS 32
#define LATHE_INPUT_AXES 4
#define LATHE_INPUT_NO_ACTION 32u
#define LATHE_INPUT_MARKS 24
#define LATHE_LOCAL_PLAYERS 4
#define LATHE_FINGERS 10
#define LATHE_ONLINE_PORT 27015
#define LATHE_STRETCH_TURNING 0.004
#define LATHE_PI 3.14159265f
#define LATHE_OSC_ADDRESS_MOST 128
#define LATHE_OSC_VALUES_MOST 16
#define LATHE_OSC_WORDS_MOST 256
#define LATHE_WALKER_ORDERS 16
#define LATHE_OUTLINE_POINTS 32
#define LATHE_FOLLOW_TARGETS 4
#define LATHE_LAYERS_ALL 0xffffffffu
#define LATHE_IMPORT_WORD_MOST 260

#include "vectors.h"

namespace lathe {

	enum class field_kind : uint8_t {

		BOOLEAN,
		INT8,
		INT16,
		INT32,
		INT64,
		UINT8,
		UINT16,
		UINT32,
		UINT64,
		FLOAT32,
		FLOAT64,
		ENTITY,
		TEXT,
		BUFFER,
		ASSET,
		ENUM,
		RECORD,
		LABEL

	};

	enum class type_role : uint8_t {

		COMPONENT,
		TAG,
		RESOURCE,
		EVENT,
		VALUE,
		ROW

	};

	enum class type_clock : uint8_t {

		TICK,
		FRAME

	};

	enum class type_told : uint8_t {

		NOTHING,
		GAINED,
		LOST

	};

	enum class net_flow : uint8_t {

		NONE,
		TO_SERVER,
		TO_CLIENTS

	};

	enum class phase : uint8_t {

		INPUT,
		BEFORE_TICK,
		TICK,
		AFTER_TICK,
		FRAME,
		DRAW,
		BEFORE_SWAP,
		AFTER_SWAP

	};

	enum class access : uint8_t {

		READ,
		WRITE,
		WITH,
		WITHOUT,
		CHANGED

	};

	enum class shape_kind : int32_t {

		BOX,
		ELLIPSE

	};

	enum class shape_fill : int32_t {

		SOLID,
		LINEAR,
		RADIAL

	};

	enum class align : int32_t {

		LEFT,
		CENTER,
		RIGHT

	};

	struct entity {

		uint32_t index = 0;
		uint32_t generation = 0;

		bool valid ( ) const {

			return generation != 0;

		}

		bool operator == ( const entity& other ) const {

			return index == other.index && generation == other.generation;

		}

	};

	struct position {

		vector3d value;

	};

	struct rotation {

		quaternion value;

	};

	struct scale {

		vector3 value = { 1.0f, 1.0f, 1.0f };

	};

	struct position_2d {

		vector2d value;

	};

	enum follow_turn : uint32_t {

		FOLLOW_KEEP,
		FOLLOW_COPY,
		FOLLOW_FACE

	};

	struct follow {

		entity targets [ LATHE_FOLLOW_TARGETS ];
		float weights [ LATHE_FOLLOW_TARGETS ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		float amount = 1.0f;
		uint32_t turn = FOLLOW_KEEP;
		bool place = true;
		bool size = false;
		bool carried = true;
		bool along_x = true;
		bool along_y = true;
		bool along_z = true;
		bool spare [ 6 ] = { };
		vector3 offsets [ LATHE_FOLLOW_TARGETS ];
		quaternion twists [ LATHE_FOLLOW_TARGETS ];
		vector3 sizing = { 1.0f, 1.0f, 1.0f };
		vector3 front = { 0.0f, 0.0f, -1.0f };
		vector3 up = { 0.0f, 1.0f, 0.0f };
		vector3 rest_place;
		quaternion rest_turn;
		vector3 rest_size = { 1.0f, 1.0f, 1.0f };

	};

	struct switched_off { };

	struct resting { };

	struct stays { };

	struct placed {

		vector3d position;
		quaternion rotation;
		vector3 scale = { 1.0f, 1.0f, 1.0f };

	};

	struct family_facts {

		entity parent;
		const entity* children = nullptr;
		int32_t count = 0;

		const entity* begin ( ) const {

			return children;

		}

		const entity* end ( ) const {

			return children + count;

		}

	};

	struct rotation_2d {

		float angle = 0.0f;

	};

	struct scale_2d {

		vector2 value = { 1.0f, 1.0f };

	};

	enum shape_2d_kind : uint32_t {

		SHAPE_2D_BOX = 0,
		SHAPE_2D_CIRCLE = 1

	};

	struct shape_2d {

		uint32_t kind = SHAPE_2D_BOX;
		vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };

	};

	struct camera_2d {

		float height = 10.0f;
		vector4 background = { 0.0f, 0.0f, 0.0f, 0.0f };
		float pixels = 0.0f;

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

	struct tick {

		double step = 0.0;
		int64_t number = 0;
		int32_t rate = 60;
		uint32_t spare = 0;

	};

	struct input_event {

		uint32_t action = 0;
		uint32_t down = 0;
		float fraction = 0.0f;
		vector2 move;
		vector2 aim;

	};

	struct input {

		vector2 move;
		vector2 look;
		float axes [ LATHE_INPUT_AXES ] = { };
		uint32_t buttons = 0;
		uint32_t pressed = 0;
		vector2 aim;
		vector2 start_move;
		vector2 start_aim;
		uint32_t start_buttons = 0;
		uint32_t lost = 0;
		uint32_t event_count = 0;
		input_event events [ LATHE_INPUT_EVENTS ];

	};

	struct local_inputs {

		uint32_t present = 0;
		uint32_t spare = 0;
		input players [ LATHE_LOCAL_PLAYERS ];

		bool joined ( int32_t player ) const {

			return player >= 0 && player < LATHE_LOCAL_PLAYERS && ( present >> player & 1u ) != 0;

		}

	};

	struct view {

		int32_t width = 0;
		int32_t height = 0;
		float blend = 0.0f;
		uint32_t spare = 0;
		double time = 0.0;

	};

	enum cursor_mode : uint32_t {

		CURSOR_AUTO = 0,
		CURSOR_SHOWN = 1,
		CURSOR_HELD = 2

	};

	struct cursor {

		uint32_t mode = CURSOR_AUTO;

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
		uint32_t spare = 0;

	};

	struct mirror_3d {

		float strength = 1.0f;
		float reach = 20.0f;
		float thick = 0.3f;
		float rough = 0.5f;

	};

	struct focus_3d {

		entity target;
		float distance = 10.0f;
		float blur = 1.0f;
		float most = 0.03f;
		int32_t blades = 0;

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

	};

	enum quality_3d_level : uint32_t {

		QUALITY_3D_LOW = 0,
		QUALITY_3D_MEDIUM = 1,
		QUALITY_3D_HIGH = 2,
		QUALITY_3D_OWN = 3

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
		uint32_t spare = 0;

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
		bool spare [ 3 ] = { };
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
		uint32_t spare = 0;

	};

	enum sound_falloff : uint32_t {

		SOUND_INVERSE = 0,
		SOUND_LINEAR = 1,
		SOUND_SQUARE = 2,
		SOUND_CURVE = 3

	};

	struct sound_3d {

		text clip;
		float volume = 1.0f;
		float pitch = 1.0f;
		float near = 1.0f;
		float far = 40.0f;
		bool loop = true;
		bool playing = true;
		bool spare [ 6 ] = { };
		text bus;
		uint32_t falloff = SOUND_INVERSE;
		curve levels;
		float cone_inner = 360.0f;
		float cone_outer = 360.0f;
		float cone_level = 0.0f;
		float doppler = 0.0f;
		int32_t priority = 0;
		float speed = 1.0f;
		float walls = 0.0f;
		float air = 1.0f;
		float paths = 0.0f;
		float echoes = 1.0f;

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

	struct listener_3d {

		float volume = 1.0f;
		bool active = true;
		bool spare [ 3 ] = { };

	};

	enum surface_kind : uint32_t {

		SURFACE_STONE = 0,
		SURFACE_BRICK = 1,
		SURFACE_WOOD = 2,
		SURFACE_PLASTER = 3,
		SURFACE_GLASS = 4,
		SURFACE_METAL = 5,
		SURFACE_EARTH = 6,
		SURFACE_WATER = 7,
		SURFACE_CLOTH = 8

	};

	struct surface_3d {

		uint32_t kind = SURFACE_STONE;
		float density = 0.0f;

	};

	struct air_3d {

		float temperature = 20.0f;
		float humidity = 50.0f;
		float pressure = 101.325f;
		float loss = 1.0f;

	};

	enum ambience_shape : uint32_t {

		AMBIENCE_BOX = 0,
		AMBIENCE_BALL = 1,
		AMBIENCE_EVERYWHERE = 2

	};

	struct ambience_3d {

		uint32_t shape = AMBIENCE_BOX;
		vector3 size = { 10.0f, 4.0f, 10.0f };
		float edge = 3.0f;
		float fade = 2.0f;
		float volume = 1.0f;
		int32_t priority = 0;
		bool active = true;
		bool spare [ 3 ] = { };

	};

	enum ambience_kind : uint32_t {

		AMBIENCE_BED = 0,
		AMBIENCE_SHOT = 1,
		AMBIENCE_FIELD = 2

	};

	struct ambience_layer_3d {

		text clip;
		text bus;
		uint32_t kind = AMBIENCE_BED;
		float volume = 1.0f;
		float every_least = 5.0f;
		float every_most = 20.0f;
		float near = 5.0f;
		float far = 20.0f;
		float pitch_swing = 0.1f;
		bool spare [ 4 ] = { };

	};

	enum echoes_mode : uint32_t {

		ECHOES_BAKED = 0,
		ECHOES_LIVE = 1

	};

	struct echoes_3d {

		text bus;
		uint32_t mode = ECHOES_BAKED;
		float level = 0.0f;

	};

	struct echo_point_3d {

		float low = 0.05f;
		float middle = 0.05f;
		float high = 0.05f;
		float span = 1.0f;
		float level = -60.0f;
		bool baked = false;
		bool spare [ 3 ] = { };

	};

	struct model_3d {

		text path;

	};

	struct animation_3d {

		text clip;
		float time = 0.0f;
		float speed = 1.0f;
		float start = 0.0f;
		bool loop = true;
		bool playing = true;
		bool spare [ 2 ] = { };

	};

	enum body_kind : uint32_t {

		BODY_DYNAMIC = 0,
		BODY_KINEMATIC = 1,
		BODY_STATIC = 2

	};

	enum collider_shape : uint32_t {

		COLLIDER_BOX = 0,
		COLLIDER_SPHERE = 1,
		COLLIDER_CAPSULE = 2,
		COLLIDER_CYLINDER = 3,
		COLLIDER_CONE = 4,
		COLLIDER_MODEL = 5,
		COLLIDER_WRAP = 6,
		COLLIDER_PIECES = 7,
		COLLIDER_HEIGHTS = 8

	};

	enum collider_2d_shape : uint32_t {

		COLLIDER_2D_BOX = 0,
		COLLIDER_2D_CIRCLE = 1,
		COLLIDER_2D_CAPSULE = 2,
		COLLIDER_2D_OUTLINE = 3

	};

	enum collision_kind : uint32_t {

		COLLISION_BEGIN = 0,
		COLLISION_END = 1

	};

	struct rigid_body_3d {

		uint32_t kind = BODY_DYNAMIC;
		float mass = 1.0f;
		float linear_damping = 0.0f;
		float angular_damping = 0.05f;
		float gravity_scale = 1.0f;
		vector3 velocity;
		vector3 angular_velocity;
		float sleep_time = 0.0f;
		bool can_sleep = true;
		bool asleep = false;
		bool lock_rotation = false;
		bool spare = false;

	};

	struct collider_3d {

		uint32_t shape = COLLIDER_BOX;
		vector3 size = { 1.0f, 1.0f, 1.0f };
		float radius = 0.5f;
		float height = 1.0f;
		vector3 center;
		float friction = 0.6f;
		float bounce = 0.0f;
		uint32_t layer = 0;
		bool sensor = false;
		bool part = false;
		bool spare [ 6 ] = { };
		int32_t pieces = 16;
		float slack = 0.02f;
		text surface;
		text model;

	};

	struct heights_3d {

		text picture;
		vector3 size = { 100.0f, 10.0f, 100.0f };
		bool spare [ 4 ] = { };

	};

	struct rigid_body_2d {

		uint32_t kind = BODY_DYNAMIC;
		float mass = 1.0f;
		float linear_damping = 0.0f;
		float angular_damping = 0.05f;
		float gravity_scale = 1.0f;
		vector2 velocity;
		float angular_velocity = 0.0f;
		float sleep_time = 0.0f;
		bool can_sleep = true;
		bool asleep = false;
		bool lock_rotation = false;
		bool spare = false;

	};

	struct collider_2d {

		uint32_t shape = COLLIDER_2D_BOX;
		vector2 size = { 1.0f, 1.0f };
		float radius = 0.5f;
		float height = 1.0f;
		vector2 center;
		float friction = 0.6f;
		float bounce = 0.0f;
		uint32_t layer = 0;
		bool sensor = false;
		bool part = false;
		bool spare [ 6 ] = { };
		text surface;

	};

	struct outline_2d {

		vector2 points [ LATHE_OUTLINE_POINTS ] = { { -0.5f, -0.5f }, { 0.5f, -0.5f }, { 0.5f, 0.5f }, { -0.5f, 0.5f } };
		uint32_t count = 4;
		bool closed = true;
		bool spare [ 3 ] = { };

	};

	struct collision_3d {

		entity a;
		entity b;
		vector3 point;
		vector3 normal;
		float speed = 0.0f;
		float sliding = 0.0f;
		uint32_t kind = COLLISION_BEGIN;
		bool sensor = false;
		bool spare [ 3 ] = { };

	};

	struct collision_2d {

		entity a;
		entity b;
		vector2 point;
		vector2 normal;
		float speed = 0.0f;
		float sliding = 0.0f;
		uint32_t kind = COLLISION_BEGIN;
		bool sensor = false;
		bool spare [ 3 ] = { };

	};

	struct flow {

		float speed = 1.0f;
		uint32_t paused = 0;

	};

	struct random_settings {

		uint64_t seed = 1;

	};

	enum joint_kind : uint32_t {

		JOINT_FIXED = 0,
		JOINT_HINGE = 1,
		JOINT_SLIDER = 2,
		JOINT_BALL = 3,
		JOINT_DISTANCE = 4,
		JOINT_SPRING = 5,
		JOINT_CONE = 6,
		JOINT_PULL = 7,
		JOINT_GEAR = 8,
		JOINT_WHEEL = 9,
		JOINT_PER_AXIS = 10

	};

	enum joint_2d_kind : uint32_t {

		JOINT_2D_FIXED = 0,
		JOINT_2D_PIN = 1,
		JOINT_2D_SLIDER = 2,
		JOINT_2D_DISTANCE = 3,
		JOINT_2D_SPRING = 4,
		JOINT_2D_GEAR = 5,
		JOINT_2D_WHEEL = 6

	};

	enum axis_hold : uint32_t {

		AXIS_LOOSE = 0,
		AXIS_RANGED = 1,
		AXIS_HELD = 2

	};

	struct joint_3d {

		entity body;
		entity to;
		uint32_t kind = JOINT_BALL;
		vector3 anchor;
		vector3 axis = { 0.0f, 1.0f, 0.0f };
		vector3 side = { 1.0f, 0.0f, 0.0f };
		vector3 far_end;
		bool collide = false;
		bool limited = false;
		bool motor = false;
		bool broken = false;
		bool exact = false;
		bool spare [ 7 ] = { };
		float lower = 0.0f;
		float upper = 0.0f;
		vector2 swing;
		float motor_speed = 0.0f;
		float motor_strength = 100.0f;
		float length = -1.0f;
		float hertz = 2.0f;
		float damping = 0.5f;
		vector2 teeth = { 1.0f, 1.0f };
		float strength = 0.0f;
		float turn_strength = 0.0f;
		float force = 0.0f;
		float torque = 0.0f;
		float moved = 0.0f;

	};

	struct rope_3d {

		entity to;
		vector3 start;
		vector3 end;
		vector4 color = { 0.62f, 0.5f, 0.36f, 1.0f };
		float length = -1.0f;
		uint32_t pieces = 16;
		float radius = 0.03f;
		float mass = 1.0f;
		float friction = 0.6f;
		float bend = 0.0f;
		float damping = 0.5f;
		float strength = 0.0f;
		float cut_at = -1.0f;
		uint32_t layer = 0;
		float force = 0.0f;
		bool collide = true;
		bool spare [ 3 ] = { };

	};

	struct rope_2d {

		entity to;
		vector2 start;
		vector2 end;
		vector4 color = { 0.62f, 0.5f, 0.36f, 1.0f };
		float length = -1.0f;
		uint32_t pieces = 16;
		float radius = 0.03f;
		float mass = 1.0f;
		float friction = 0.6f;
		float bend = 0.0f;
		float damping = 0.5f;
		float strength = 0.0f;
		float cut_at = -1.0f;
		uint32_t layer = 0;
		float force = 0.0f;
		bool collide = true;
		bool spare [ 3 ] = { };

	};

	struct conveyor_3d {

		vector3 speed = { 1.0f, 0.0f, 0.0f };
		float turn = 0.0f;

	};

	struct conveyor_2d {

		vector2 speed = { 1.0f, 0.0f };
		float turn = 0.0f;

	};

	struct one_way_3d {

		vector3 open = { 0.0f, 1.0f, 0.0f };
		float spread = 60.0f;

	};

	struct one_way_2d {

		vector2 open = { 0.0f, 1.0f };
		float spread = 60.0f;

	};

	enum vehicle_kind : uint32_t {

		VEHICLE_WHEELS = 0,
		VEHICLE_TRACKS = 1,
		VEHICLE_HOVER = 2

	};

	enum vehicle_split : uint32_t {

		SPLIT_OPEN = 0,
		SPLIT_LIMITED = 1,
		SPLIT_LOCKED = 2

	};

	struct vehicle {

		uint32_t kind = VEHICLE_WHEELS;
		float throttle = 0.0f;
		float steer = 0.0f;
		float brake = 0.0f;
		float hold = 0.0f;
		float steer_rate = 3.0f;
		float steer_ease = 30.0f;
		float torque = 300.0f;
		float idle = 900.0f;
		float peak = 4000.0f;
		float limit = 6500.0f;
		float engine_inertia = 0.2f;
		float engine_drag = 0.2f;
		uint32_t gears = 5;
		float low_gear = 3.6f;
		float high_gear = 0.8f;
		float reverse_gear = 3.4f;
		float final_gear = 3.7f;
		float shift_up = 5700.0f;
		float shift_down = 2200.0f;
		float shift_time = 0.25f;
		uint32_t split = SPLIT_OPEN;
		float split_torque = 400.0f;
		float assist = 1.0f;
		float drag = 0.45f;
		float press = 0.0f;
		float lean = 0.6f;
		float sway = 0.3f;
		float balance = 0.0f;
		float turn_torque = 20000.0f;
		float turn_speed = 70.0f;
		float thrust = 12000.0f;
		float glide = 2.0f;
		bool automatic = true;
		bool spare [ 3 ] = { };
		int32_t gear = 0;
		float engine_speed = 0.0f;
		float shifting = 0.0f;
		float steered = 0.0f;
		float carried = 0.0f;
		float speed = 0.0f;

	};

	struct vehicle_wheel {

		float radius = 0.35f;
		float width = 0.22f;
		float mass = 18.0f;
		float up = 0.1f;
		float down = 0.15f;
		float hertz = 1.7f;
		float damping = 0.5f;
		float turn = 0.0f;
		float brake = 1500.0f;
		float hold = 0.0f;
		float grip = 1.1f;
		float side_grip = 1.0f;
		float peak_slip = 0.1f;
		float side_peak_slip = 0.14f;
		float slide = 0.8f;
		float rolling = 0.015f;
		bool driven = false;
		bool homed = false;
		bool touching = false;
		bool spare = false;
		vector3 home;
		float carries = 0.0f;
		float spin = 0.0f;
		float roll = 0.0f;
		float lift = 0.0f;
		float bend = 0.0f;
		float side_bend = 0.0f;
		float turned = 0.0f;
		float load = 0.0f;
		float slip = 0.0f;
		float skid = 0.0f;
		entity ground;
		vector3d point;

	};

	enum cloth_hold : uint32_t {

		CLOTH_LOOSE = 0,
		CLOTH_TOP = 1,
		CLOTH_CORNERS = 2,
		CLOTH_SIDE = 3,
		CLOTH_ROUND = 4

	};

	struct cloth_3d {

		text model;
		text picture;
		vector4 color = { 0.8f, 0.8f, 0.8f, 1.0f };
		float metal = 0.0f;
		float rough = 0.9f;
		vector2 size = { 2.0f, 2.0f };
		int32_t columns = 24;
		int32_t rows = 24;
		uint32_t hold = CLOTH_TOP;
		float weight = 0.2f;
		float stretch = 0.005f;
		float shear = 0.05f;
		float bend = 0.05f;
		float strength = 0.0f;
		float damping = 0.2f;
		float air = 1.2f;
		float thickness = 0.01f;
		float friction = 0.4f;
		float rate = 480.0f;
		uint32_t layer = 0;
		bool collide = true;
		bool folds = false;
		bool spare [ 6 ] = { };

	};

	enum soft_shape : uint32_t {

		SOFT_BALL = 0,
		SOFT_BOX = 1,
		SOFT_MODEL = 2

	};

	struct soft_body_3d {

		uint32_t shape = SOFT_BALL;
		vector3 size = { 1.0f, 1.0f, 1.0f };
		text model;
		text picture;
		vector4 color = { 0.8f, 0.8f, 0.8f, 1.0f };
		float metal = 0.0f;
		float rough = 0.4f;
		int32_t cells = 6;
		float mass = 1.0f;
		float stiffness = 20.0f;
		float bulge = 0.4f;
		float damping = 0.2f;
		float air = 0.0f;
		float friction = 0.6f;
		float rate = 480.0f;
		uint32_t layer = 0;
		bool collide = true;
		bool spare [ 3 ] = { };

	};

	struct soft_pin_3d {

		entity held;
		float radius = 0.1f;
		uint32_t spare = 0;

	};

	struct drops_3d {

		vector3 size = { 1.0f, 1.0f, 1.0f };
		float spacing = 0.1f;
		int32_t most = 4000;
		float keep = 0.0f;
		vector4 color = { 0.15f, 0.4f, 0.55f, 0.7f };
		float metal = 0.0f;
		float rough = 0.05f;
		float density = 1000.0f;
		float thick = 1.0f;
		float cling = 0.0f;
		float friction = 0.1f;
		float damping = 0.0f;
		float gravity_scale = 1.0f;
		float rate = 240.0f;
		uint32_t layer = 0;
		bool collide = true;
		bool spare [ 3 ] = { };

	};

	struct liquid_spout_3d {

		entity liquid;
		float flow = 10.0f;
		float speed = 2.0f;
		float radius = 0.1f;
		uint32_t spare = 0;

	};

	struct liquid_meter_3d {

		entity liquid;
		vector3 size = { 1.0f, 1.0f, 1.0f };
		float liters = 0.0f;

	};

	enum enclosure_gravity : uint32_t {

		ENCLOSURE_AROUND = 0,
		ENCLOSURE_OWN = 1

	};

	struct enclosure {

		uint32_t gravity_from = ENCLOSURE_AROUND;
		vector3 gravity = { 0.0f, -9.81f, 0.0f };
		float felt = 0.0f;
		vector3 size = { 0.0f, 0.0f, 0.0f };
		vector3 center;
		bool gathers = false;
		bool apart = false;
		bool spare [ 2 ] = { };

	};

	struct enclosure_event {

		entity what;
		entity enclosure;
		bool entered = false;
		bool spare [ 7 ] = { };

	};

	enum zone_kind : uint32_t {

		ZONE_PUSH = 0,
		ZONE_DRAW = 1,
		ZONE_WATER = 2

	};

	enum zone_fade : uint32_t {

		ZONE_FADE_NONE = 0,
		ZONE_FADE_DISTANCE = 1,
		ZONE_FADE_SQUARE = 2

	};

	struct force_zone_3d {

		uint32_t kind = ZONE_PUSH;
		vector3 push = { 0.0f, 10.0f, 0.0f };
		float pull = 10.0f;
		float near = 1.0f;
		uint32_t fade = ZONE_FADE_NONE;
		float density = 1000.0f;
		vector3 flow;
		float gust = 0.0f;
		float drag = 0.0f;
		float turn_drag = 0.0f;
		uint32_t layers = 0xFFFFFFFFu;
		float smash = 0.0f;
		bool by_mass = true;
		bool spare [ 7 ] = { };

	};

	struct force_zone_2d {

		uint32_t kind = ZONE_PUSH;
		vector2 push = { 0.0f, 10.0f };
		float pull = 10.0f;
		float near = 1.0f;
		uint32_t fade = ZONE_FADE_NONE;
		float density = 2.0f;
		vector2 flow;
		float drag = 0.0f;
		float turn_drag = 0.0f;
		uint32_t layers = 0xFFFFFFFFu;
		bool by_mass = true;
		bool spare [ 3 ] = { };

	};

	struct joint_2d {

		entity body;
		entity to;
		uint32_t kind = JOINT_2D_PIN;
		vector2 anchor;
		vector2 axis = { 0.0f, 1.0f };
		vector2 far_end;
		bool collide = false;
		bool limited = false;
		bool motor = false;
		bool broken = false;
		bool exact = false;
		bool spare [ 7 ] = { };
		float lower = 0.0f;
		float upper = 0.0f;
		float motor_speed = 0.0f;
		float motor_strength = 100.0f;
		float length = -1.0f;
		float hertz = 2.0f;
		float damping = 0.5f;
		vector2 teeth = { 1.0f, 1.0f };
		float strength = 0.0f;
		float turn_strength = 0.0f;
		float force = 0.0f;
		float torque = 0.0f;
		float moved = 0.0f;

	};

	struct joint_axes_3d {

		uint32_t move_side = AXIS_HELD;
		uint32_t move_across = AXIS_HELD;
		uint32_t move_along = AXIS_HELD;
		uint32_t turn_side = AXIS_LOOSE;
		uint32_t turn_across = AXIS_LOOSE;
		uint32_t turn_along = AXIS_LOOSE;
		vector3 lower;
		vector3 upper;
		vector3 target;
		vector3 hertz;
		vector3 damping = { 1.0f, 1.0f, 1.0f };
		vector3 strength;

	};

	struct joint_pose_3d {

		quaternion target;
		vector3 spin;
		float hertz = 4.0f;
		float damping = 1.0f;
		float strength = 0.0f;

	};

	struct servo {

		float target = 0.0f;
		float speed = 0.0f;
		float hertz = 4.0f;
		float damping = 1.0f;
		float strength = 0.0f;
		bool lift = true;
		bool started = false;
		bool spare [ 2 ] = { };
		float goal = 0.0f;

	};

	struct servo_reach {

		entity to;
		vector3 goal;
		vector3 tip;
		bool on = true;
		bool turns = false;
		bool spare [ 2 ] = { };
		float left = 0.0f;

	};

	struct joint_break {

		entity joint;
		float force = 0.0f;
		float torque = 0.0f;

	};

	enum break_hold : uint32_t {

		BREAK_LOOSE = 0,
		BREAK_BOTTOM = 1,
		BREAK_TOP = 2,
		BREAK_SIDES = 3,
		BREAK_ROUND = 4

	};

	struct breakable_3d {

		int32_t pieces = 24;
		uint32_t seed = 1;
		float crowd = 0.0f;
		float strength = 50.0f;
		float reach = 0.5f;
		uint32_t hold = BREAK_BOTTOM;
		float density = 2000.0f;
		float keep = 0.0f;
		vector4 inside_color = { 0.6f, 0.6f, 0.6f, 1.0f };
		text inside;

	};

	enum broken_shape : uint32_t {

		BROKEN_CUBE = 0,
		BROKEN_SPHERE = 1,
		BROKEN_CYLINDER = 2,
		BROKEN_CONE = 3,
		BROKEN_MODEL = 4

	};

	struct broken_3d {

		int64_t since = 0;
		text model;
		uint32_t shape = BROKEN_CUBE;
		vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };
		float metal = 0.0f;
		float rough = 0.5f;
		vector3 hit;
		vector3 middle;
		uint32_t held [ 8 ] = { };
		uint32_t spare = 0;
		entity from;

	};

	struct break_3d {

		entity whole;
		entity by;
		vector3 point;
		float impulse = 0.0f;
		int32_t loose = 0;
		uint32_t spare = 0;

	};

	enum take_after : uint32_t {

		TAKE_STAY = 0,
		TAKE_AGAIN = 1,
		TAKE_RETURN = 2,
		TAKE_LET_GO = 3

	};

	struct take_3d {

		text take;
		float start = 0.0f;
		float end = 0.0f;
		float speed = 1.0f;
		uint32_t after = TAKE_STAY;
		float at = 0.0f;
		bool playing = true;
		bool begun = false;
		bool back = false;
		bool jumped = false;
		vector3d place;
		quaternion turn;

	};

	enum taken_kind : uint32_t {

		TAKEN_BODY = 0,
		TAKEN_PIECE = 1,
		TAKEN_SOFT = 2

	};

	struct taken_3d {

		entity by;
		int32_t track = 0;
		uint32_t kind = TAKEN_BODY;

	};

	struct take_event {

		entity one;
		float at = 0.0f;
		uint32_t spare = 0;

	};

	enum walker_key : uint32_t {

		WALKER_JUMP = 1,
		WALKER_CROUCH = 2,
		WALKER_DROP = 4

	};

	enum walker_moment : uint32_t {

		WALKER_LEFT = 0,
		WALKER_JUMPED = 1,
		WALKER_LANDED = 2,
		WALKER_BUMPED = 3,
		WALKER_SWIM_BEGAN = 4,
		WALKER_SWIM_ENDED = 5

	};

	struct walker_order {

		vector3 wish;
		float at = 0.0f;
		uint32_t keys = 0;

	};

	struct walker {

		float radius = 0.35f;
		float height = 1.8f;
		float crouch_height = 1.2f;
		float step = 0.35f;
		float slope = 50.0f;
		float speed = 5.0f;
		float crouch_speed = 2.5f;
		float acceleration = 50.0f;
		float braking = 50.0f;
		float air_acceleration = 10.0f;
		float jump_height = 1.0f;
		float late_jump = 0.1f;
		float early_jump = 0.1f;
		float gravity_scale = 1.0f;
		float mass = 80.0f;
		float swim_speed = 2.0f;
		float swim_acceleration = 8.0f;
		float swim_braking = 10.0f;
		float swim_rise = 0.6f;
		float swim_depth = 0.75f;
		float swim_jump_height = 1.6f;
		uint32_t layers = 0xFFFFFFFFu;
		vector3 wish;
		bool jump = false;
		bool crouch = false;
		bool grounded = false;
		bool crouched = false;
		uint32_t order_count = 0;
		walker_order orders [ LATHE_WALKER_ORDERS ];
		bool jumped = false;
		bool drop = false;
		bool swimming = false;
		bool placed = false;
		vector3d velocity;
		double in_air = 0.0;
		double jump_asked = 1000.0;
		entity stands_on;
		vector3 stands_at;
		vector3 ground;
		vector3 carry;
		float carried = 0.0f;

	};

	struct walker_event {

		entity walker;
		entity other;
		vector3 point;
		vector3 normal;
		float speed = 0.0f;
		float fraction = 0.0f;
		uint32_t kind = WALKER_LEFT;
		uint32_t spare = 0;

	};

	struct thrown {

		vector3d velocity;
		vector3 spin;
		float moment = 0.0f;
		float radius = 0.1f;
		float gravity_scale = 1.0f;
		float bounce = 0.4f;
		float friction = 0.3f;
		float rest_speed = 0.3f;
		uint32_t layers = 0xFFFFFFFFu;
		entity thrower;
		vector3 ground;
		bool sliding = false;
		bool resting = false;
		bool spare [ 2 ] = { };

	};

	struct thrown_event {

		entity thrown;
		entity other;
		vector3 point;
		vector3 normal;
		float speed = 0.0f;
		float fraction = 0.0f;
		bool rested = false;
		bool spare [ 7 ] = { };

	};

	struct physics_settings {

		vector3 gravity = { 0.0f, -9.81f, 0.0f };
		vector2 gravity_2d = { 0.0f, -9.81f };
		int32_t substeps = 4;
		int32_t debris = 1000;
		uint32_t spare = 0;
		uint32_t layers [ 32 ] = {

			0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu,
			0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu,
			0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu,
			0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu

		};

	};

	enum class asset_state : uint32_t {

		ABSENT,
		LOADING,
		READY,
		MISSING

	};

	enum class part_state : uint32_t {

		ABSENT,
		COMING,
		READY,
		FAILED

	};

	enum class part_verb : uint32_t {

		STATE,
		FETCH,
		STOP,
		SIZE,
		GOT

	};

	enum class asset_verb : uint32_t {

		STATE,
		LOAD,
		DROP,
		LEFT

	};

	struct asset {

		uint64_t key = 0;

		bool valid ( ) const {

			return key != 0;

		}

		bool operator == ( const asset& other ) const {

			return key == other.key;

		}

	};

	template < typename type >
	struct buffer {

		uint32_t slot = 0;
		uint32_t generation = 0;

	};

	template < typename kind, typename held >
	struct map_entry {

		kind key { };
		held value { };

	};

	template < typename type >
	struct map_given {

		using plain = type;

	};

	template < typename kind, typename held >
	struct map {

		uint32_t slot = 0;
		uint32_t generation = 0;

	};

	template < typename kind >
	bool map_before ( const kind& a, const kind& b ) {

		return a < b;

	}

	inline bool map_before ( const entity& a, const entity& b ) {

		return a.index != b.index ? a.index < b.index : a.generation < b.generation;

	}

	inline bool map_before ( const asset& a, const asset& b ) {

		return a.key < b.key;

	}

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
		bool spare [ 2 ] = { };
		uint32_t layer = 0;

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

	enum nav_mesh_3d_from : uint32_t {

		NAV_MESH_3D_SCENE = 0,
		NAV_MESH_3D_CHILDREN = 1

	};

	struct nav_mesh_3d {

		float agent_radius = 0.4f;
		float agent_height = 2.0f;
		float climb = 0.4f;
		float slope = 45.0f;
		float cell_size = 0.2f;
		int32_t tile_cells = 64;
		uint32_t from = NAV_MESH_3D_SCENE;
		uint32_t layers = 0xFFFFFFFFu;
		uint64_t built = 0;
		buffer < uint8_t > baked;

	};

	enum nav_agent_3d_state : uint32_t {

		NAV_AGENT_IDLE = 0,
		NAV_AGENT_MOVING = 1,
		NAV_AGENT_ARRIVED = 2,
		NAV_AGENT_BLOCKED = 3

	};

	struct nav_agent_3d {

		vector3 target;
		bool going = false;
		bool face = true;
		bool spare [ 2 ] = { };
		float speed = 3.5f;
		float acceleration = 8.0f;
		float radius = 0.4f;
		float height = 2.0f;
		float stopping = 0.1f;
		float lift = 0.0f;
		uint32_t state = NAV_AGENT_IDLE;
		int32_t corner = 0;
		vector3 velocity;
		vector3 planned;
		entity mesh;
		buffer < vector3 > path;

	};

	struct nav_area_3d {

		vector3 size = { 1.0f, 1.0f, 1.0f };
		float cost = 2.0f;
		bool blocked = false;
		bool spare [ 3 ] = { };

	};

	struct nav_link_3d {

		vector3 end = { 0.0f, 0.0f, 2.0f };
		float cost = 1.0f;
		bool both_ways = true;
		bool spare [ 3 ] = { };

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

	struct bone_2d {

		float length = 1.0f;
		vector2 rest_position;
		float rest_angle = 0.0f;
		vector2 rest_scale = { 1.0f, 1.0f };

	};

	struct skin_2d {

		entity bones [ 8 ];
		buffer < uint8_t > weights;
		buffer < uint8_t > binds;
		uint32_t columns = 1;
		uint32_t rows = 1;

	};

	enum ik_2d_kind : uint32_t {

		IK_2D_TWO_BONE = 0,
		IK_2D_CCD = 1

	};

	struct ik_2d {

		entity target;
		uint32_t kind = IK_2D_TWO_BONE;
		uint32_t chain = 2;
		uint32_t iterations = 10;
		float weight = 1.0f;
		int32_t order = 0;
		bool flip = false;
		bool spare [ 3 ] = { };

	};

	struct clip_2d {

		buffer < uint8_t > tracks;
		text names;
		float length = 1.0f;
		float rate = 30.0f;
		bool loop = true;
		bool spare [ 7 ] = { };

	};

	struct animator_2d {

		entity clip;
		entity next;
		float time = 0.0f;
		float speed = 1.0f;
		float next_time = 0.0f;
		float fade = 0.25f;
		float faded = 0.0f;
		bool playing = true;
		bool spare [ 3 ] = { };

	};

	struct animation_event_2d {

		entity who;
		entity clip;
		uint32_t key = 0;
		float time = 0.0f;

	};

	constexpr uint32_t event_key ( const char* name ) {

		uint32_t hash = 2166136261u;

		for ( int32_t i = 0; name && name [ i ]; i++ ) {

			hash ^= static_cast < uint8_t > ( name [ i ] );
			hash *= 16777619u;

		}

		return hash;

	}

	struct skeleton_3d {

		buffer < uint8_t > pose;
		buffer < uint8_t > before;
		uint32_t joints = 0;
		uint32_t weights = 0;
		vector3 moved;
		uint32_t spare = 0;

	};

	struct animator_3d {

		text machine;
		text clip;
		text next;
		float time = 0.0f;
		float speed = 1.0f;
		float next_time = 0.0f;
		float fade = 0.25f;
		float faded = 0.0f;
		bool loop = true;
		bool playing = true;
		bool root_motion = false;
		bool spare = false;
		uint32_t keys [ 16 ] = { };
		float values [ 16 ] = { };
		buffer < uint8_t > state;

		void set ( const char* name, float value ) {

			uint32_t key = event_key ( name );

			for ( int32_t i = 0; i < 16; i++ ) {

				if ( keys [ i ] == key ) {

					values [ i ] = value;

					return;

				}

			}

			for ( int32_t i = 0; i < 16; i++ ) {

				if ( keys [ i ] == 0 ) {

					keys [ i ] = key;
					values [ i ] = value;

					return;

				}

			}

		}

		float get ( const char* name, float fallback = 0.0f ) const {

			uint32_t key = event_key ( name );

			for ( int32_t i = 0; i < 16; i++ )
				if ( keys [ i ] == key )
					return values [ i ];

			return fallback;

		}

		void fire ( const char* name ) {

			set ( name, 1.0f );

		}

	};

	struct gesture_3d {

		uint32_t gesture = 0;
		uint32_t section = 0;
		uint32_t next = 0;
		float speed = 1.0f;
		bool start = true;
		bool playing = false;
		bool ending = false;
		bool spare = false;
		float weight = 0.0f;
		float time = 0.0f;
		uint32_t now_gesture = 0;
		uint32_t now_section = 0;
		uint32_t left_gesture = 0;
		uint32_t left_section = 0;
		float left_time = 0.0f;
		float faded = 0.0f;

		void play ( const char* name, const char* from = "" ) {

			gesture = event_key ( name );
			section = from && from [ 0 ] ? event_key ( from ) : 0;
			next = 0;
			start = true;

		}

		void then ( const char* name ) {

			next = event_key ( name );

		}

		void stop ( ) {

			start = false;
			playing = false;

		}

		bool is_playing ( ) const {

			return playing || start;

		}

	};

	enum arrive_3d_turn : uint32_t {

		ARRIVE_3D_KEEP = 0,
		ARRIVE_3D_FACE = 1,
		ARRIVE_3D_MATCH = 2

	};

	struct arrive_3d {

		entity target;
		vector3 place;
		float gap = 0.0f;
		uint32_t turn = ARRIVE_3D_FACE;
		bool active = true;
		bool move = true;
		bool spare [ 2 ] = { };

	};

	struct stepped_3d {

		float rate = 12.0f;
		float start = 0.0f;
		buffer < uint8_t > held;
		text materials;

	};

	struct morph_3d {

		float amount = 1.0f;
		uint32_t keys [ 64 ] = { };
		float values [ 64 ] = { };

		int32_t find ( uint32_t key ) const {

			for ( int32_t i = 0; key != 0 && i < 64; i++ )
				if ( keys [ i ] == key )
					return i;

			return -1;

		}

		bool set ( const char* name, float value ) {

			uint32_t key = event_key ( name );
			int32_t at = find ( key );

			for ( int32_t i = 0; at < 0 && i < 64; i++ )
				if ( keys [ i ] == 0 )
					at = i;

			if ( at < 0 )
				return false;

			keys [ at ] = key;
			values [ at ] = value;

			return true;

		}

		float get ( const char* name, float fallback = 0.0f ) const {

			int32_t at = find ( event_key ( name ) );

			return at < 0 ? fallback : values [ at ];

		}

		void clear ( const char* name ) {

			int32_t at = find ( event_key ( name ) );

			if ( at < 0 )
				return;

			keys [ at ] = 0;
			values [ at ] = 0.0f;

		}

	};

	struct animation_event_3d {

		entity who;
		uint32_t clip = 0;
		uint32_t key = 0;
		float time = 0.0f;
		uint32_t spare = 0;

	};

	enum ik_3d_kind : uint32_t {

		IK_3D_TWO_BONE = 0,
		IK_3D_AIM = 1,
		IK_3D_LOOK = 2,
		IK_3D_BODY = 3,
		IK_3D_HOLD = 4

	};

	struct ik_3d {

		uint32_t kind = IK_3D_TWO_BONE;
		uint32_t spare = 0;
		text joint;
		entity target;
		vector3 offset;
		vector3 pole;
		vector3 axis = { 0.0f, 0.0f, 1.0f };
		float weight = 1.0f;
		uint32_t chain = 1;
		float weights [ 8 ] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };
		float limit = 0.0f;
		int32_t order = 0;
		uint32_t padding = 0;

	};

	struct feet_3d {

		text left;
		text right;
		float height = 0.0f;
		float above = 0.5f;
		float reach = 0.6f;
		uint32_t layers = 0xFFFFFFFFu;
		float weight = 1.0f;
		vector3 pole = { 0.0f, 0.0f, 1.0f };
		bool hips = true;
		bool spare [ 7 ] = { };

	};

	struct pace_3d {

		float near = 10.0f;
		float far = 50.0f;
		int32_t slowest = 8;
		int32_t every = 0;
		int32_t since = 0;
		int32_t span = 0;
		int32_t passed = 0;
		float shown = 1.0f;

	};

	struct pace_budget {

		int32_t joints = 0;

	};

	struct legs_3d {

		text feet;
		int32_t groups = 2;
		float stride = 0.0f;
		float lift = 0.0f;
		float time = 0.25f;
		float above = 0.0f;
		float reach = 0.0f;
		uint32_t layers = 0xFFFFFFFFu;
		float ride = 1.0f;
		float tilt = 1.0f;
		float settle = 0.15f;
		float weight = 1.0f;
		vector3 pole;
		buffer < uint8_t > state;

	};

	enum tie_3d_kind : uint32_t {

		TIE_3D_FOLLOW = 0,
		TIE_3D_POINT = 1,
		TIE_3D_TWIST = 2

	};

	struct tie_3d {

		uint32_t kind = TIE_3D_FOLLOW;
		int32_t order = 0;
		text joint;
		text source;
		entity target;
		vector3 offset;
		vector3 turned;
		vector3 across = { 1.0f, 1.0f, 1.0f };
		float turn = 1.0f;
		vector3 axis = { 0.0f, 0.0f, 1.0f };
		vector3 up = { 0.0f, 1.0f, 0.0f };
		float weight = 1.0f;
		bool keep = true;
		bool spare [ 3 ] = { };

	};

	struct rig_3d {

		text rig;
		float weight = 1.0f;
		uint32_t spare = 0;
		uint32_t keys [ 64 ] = { };
		float values [ 64 ] = { };

		int32_t find ( uint32_t key ) const {

			for ( int32_t i = 0; key != 0 && i < 64; i++ )
				if ( keys [ i ] == key )
					return i;

			return -1;

		}

		bool set ( const char* name, float value ) {

			uint32_t key = event_key ( name );
			int32_t at = find ( key );

			for ( int32_t i = 0; at < 0 && i < 64; i++ )
				if ( keys [ i ] == 0 )
					at = i;

			if ( at < 0 )
				return false;

			keys [ at ] = key;
			values [ at ] = value;

			return true;

		}

		float get ( const char* name, float fallback = 0.0f ) const {

			int32_t at = find ( event_key ( name ) );

			return at < 0 ? fallback : values [ at ];

		}

		void clear ( const char* name ) {

			int32_t at = find ( event_key ( name ) );

			if ( at < 0 )
				return;

			keys [ at ] = 0;
			values [ at ] = 0.0f;

		}

	};

	struct stances_3d {

		text stances;
		float weight = 1.0f;
		uint32_t spare = 0;
		uint32_t keys [ 64 ] = { };
		float values [ 64 ] = { };

		int32_t find ( uint32_t key ) const {

			for ( int32_t i = 0; key != 0 && i < 64; i++ )
				if ( keys [ i ] == key )
					return i;

			return -1;

		}

		bool set ( const char* name, float value ) {

			uint32_t key = event_key ( name );
			int32_t at = find ( key );

			for ( int32_t i = 0; at < 0 && i < 64; i++ )
				if ( keys [ i ] == 0 )
					at = i;

			if ( at < 0 )
				return false;

			keys [ at ] = key;
			values [ at ] = value;

			return true;

		}

		float get ( const char* name, float fallback = 0.0f ) const {

			int32_t at = find ( event_key ( name ) );

			return at < 0 ? fallback : values [ at ];

		}

		void clear ( const char* name ) {

			int32_t at = find ( event_key ( name ) );

			if ( at < 0 )
				return;

			keys [ at ] = 0;
			values [ at ] = 0.0f;

		}

	};

	struct wear_3d {

		uint32_t keys [ 32 ] = { };
		uint32_t values [ 32 ] = { };

		int32_t find ( uint32_t key ) const {

			for ( int32_t i = 0; key != 0 && i < 32; i++ )
				if ( keys [ i ] == key )
					return i;

			return -1;

		}

		bool put ( const char* name, uint32_t value ) {

			uint32_t key = event_key ( name );
			int32_t at = find ( key );

			for ( int32_t i = 0; at < 0 && i < 32; i++ )
				if ( keys [ i ] == 0 )
					at = i;

			if ( at < 0 )
				return false;

			keys [ at ] = key;
			values [ at ] = value;

			return true;

		}

		bool wear ( const char* slot, const char* choice ) {

			return put ( slot, choice && choice [ 0 ] ? event_key ( choice ) : 0 );

		}

		bool shape ( const char* name, float value ) {

			return put ( name, __builtin_bit_cast ( uint32_t, value ) );

		}

		bool tint ( const char* name, uint32_t color ) {

			return put ( name, color );

		}

	};

	struct rove_3d {

		text rove;
		vector3 wanted;
		float waited = 0.0f;
		float cost = 0.0f;
		uint32_t spare = 0;

	};

	struct sway_3d {

		text joint;
		float pull = 3.0f;
		float damping = 0.5f;
		float air = 0.1f;
		float gravity = 0.0f;
		float limit = 1.0f;
		float weight = 1.0f;
		int32_t order = 0;
		bool clear = true;
		bool spare [ 3 ] = { };
		buffer < uint8_t > state;

	};

	struct liquid_3d {

		float fill = 0.5f;
		float sway = 1.0f;
		float pace = 2.0f;
		float damping = 0.15f;
		vector4 top = { 1.0f, 1.0f, 1.0f, 0.25f };
		buffer < uint8_t > state;

	};

	struct lit_3d {

		uint32_t layers = 1;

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
		bool spare [ 7 ] = { };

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
		float soft = 0.5f;
		float strength = 1.0f;
		float light = 1.0f;
		uint32_t bounces = 2;
		bool live = false;
		bool spare [ 3 ] = { };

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

	struct ragdoll_3d {

		bool active = false;
		bool ragdolled = false;
		bool spare [ 2 ] = { };
		float recover = 0.5f;
		float faded = 0.5f;
		float mass = 70.0f;
		uint32_t layer = 31;
		float react = 5.0f;
		float stiffness = 80.0f;
		float damping = 12.0f;
		text description;
		buffer < uint8_t > state;
		buffer < uint8_t > back;
		buffer < uint8_t > reaction;
		float muscle = 0.0f;
		float carry = 0.0f;

	};

	struct hit_3d {

		entity who;
		vector3 point;
		vector3 impulse;

	};

	struct net_entity {

		uint32_t id = 0;
		int32_t owner = -1;
		float priority = 1.0f;
		float distance = 0.0f;

	};

	struct net_input {

		vector2 move;
		vector2 look;
		float axes [ LATHE_INPUT_AXES ] = { };
		uint32_t buttons = 0;
		uint32_t pressed = 0;
		vector2 aim;
		vector2 start_move;
		vector2 start_aim;
		uint32_t start_buttons = 0;
		uint32_t lost = 0;
		uint32_t event_count = 0;
		input_event events [ LATHE_INPUT_EVENTS ];

	};

	struct input_mark {

		float ago = 0.0f;
		uint32_t pressed = 0;
		uint32_t way = 5;

	};

	struct input_past {

		uint32_t count = 0;
		input_mark marks [ LATHE_INPUT_MARKS ];

		template < typename given_input >
		void note ( const given_input& given, double step, bool mirrored = false );

		bool pressed ( uint32_t action, float within = 0.1f );

		bool entered ( const char* motion, uint32_t action, float within = 0.1f, float pace = 0.15f, float charge = 0.6f );

		void add ( float ago, uint32_t pressed, uint32_t way );

		bool led ( const char* motion, uint32_t mark, float until, float pace, float charge ) const;

	};

	enum network_role : uint32_t {

		NETWORK_OFFLINE = 0,
		NETWORK_SERVER = 1,
		NETWORK_CLIENT = 2

	};

	enum network_end : uint32_t {

		NETWORK_END_NONE = 0,
		NETWORK_END_LEFT = 1,
		NETWORK_END_CLOSED = 2,
		NETWORK_END_LOST = 3,
		NETWORK_END_FULL = 4,
		NETWORK_END_VERSION = 5,
		NETWORK_END_STRANGER = 6,
		NETWORK_END_FAILED = 7,
		NETWORK_END_PASSWORD = 8,
		NETWORK_END_REMOVED = 9,
		NETWORK_END_LEVEL = 10,
		NETWORK_END_CODE = 11

	};

	enum lobby_state : uint32_t {

		LOBBY_CLOSED = 0,
		LOBBY_LOOKING = 1,
		LOBBY_LISTED = 2,
		LOBBY_SEEKING = 3,
		LOBBY_MATCHED = 4,
		LOBBY_FAILED = 5

	};

	struct network {

		int32_t slot = -1;
		uint32_t role = NETWORK_OFFLINE;
		int64_t server_tick = 0;
		float rtt = 0.0f;
		float delay = 0.0f;
		int32_t clients = 0;
		uint32_t corrections = 0;
		uint32_t guesses = 0;
		uint32_t wrong_guesses = 0;
		bool joining = false;
		bool watching = false;
		bool spare [ 2 ] = { };
		uint32_t ended = NETWORK_END_NONE;
		int64_t level_files = 0;
		int64_t level_bytes = 0;
		int64_t level_got = 0;
		uint32_t lobby = LOBBY_CLOSED;
		int32_t waiting = 0;

	};

	struct net_peer {

		int32_t slot = -1;
		bool joined = false;
		bool spare [ 3 ] = { };

	};

	struct net_away {

		int32_t slot = -1;
		bool away = false;
		bool spare [ 3 ] = { };

	};

	enum odd_kind : uint32_t {

		ODD_PRESSES = 0,
		ODD_HOLDS = 1,
		ODD_SWAPS = 2

	};

	struct net_odd {

		int32_t slot = -1;
		uint32_t kind = ODD_PRESSES;
		uint32_t action = 0;
		float milliseconds = 0.0f;
		float spread = 0.0f;

	};

	struct guess_answer {

		int32_t guess = 0;
		bool right = false;
		bool spare [ 3 ] = { };

	};

	struct net_sight {

		int32_t team = -1;
		float speed = 8.0f;
		float climb = 5.0f;

	};

	struct net_wall {

		vector3 size;
		vector3 center;

	};

	struct net_ahead {

		float reach = 8.0f;
		vector3 velocity;
		vector3 angular_velocity;
		bool asleep = false;
		bool spare [ 3 ] = { };

	};

	struct net_lent {

		int32_t slot = -1;
		float speed = 20.0f;

	};

	struct hit {

		entity what;
		vector3 point;
		vector3 normal;
		float distance = 0.0f;
		uint32_t surface = 0;

	};

	struct part_ray {

		entity seer;
		entity ignore;
		vector3 from;
		vector3 direction;
		float distance = 0.0f;
		float moment = 0.0f;
		bool seen = false;

	};

	struct part_hit {

		entity what;
		uint32_t bone = 0;
		vector3 point;
		vector3 normal;
		float distance = 0.0f;

		bool is ( const char* name ) const {

			return bone != 0 && bone == event_key ( name );

		}

	};

	enum probe_kind : uint32_t {

		PROBE_RAY,
		PROBE_SWEEP,
		PROBE_TOUCHING,
		PROBE_NEAREST,
		PROBE_THROUGH

	};

	struct probe {

		uint32_t kind = PROBE_RAY;
		bool flat = false;
		bool sensors = false;
		uint32_t layers = 0xFFFFFFFFu;
		vector3 from;
		vector3 direction;
		float distance = 0.0f;
		collider_3d shape;
		quaternion turn;
		entity ignore;
		entity seer;
		entity within;
		float moment = 0.0f;

	};

	struct passage {

		entity what;
		vector3 enter;
		vector3 enter_normal;
		vector3 leave;
		vector3 leave_normal;
		float from = 0.0f;
		float to = 0.0f;
		uint32_t surface = 0;
		bool starts_inside = false;
		bool ends_inside = false;

		float thickness ( ) const {

			return to - from;

		}

	};

	struct chunk_view {

		int32_t count = 0;
		const entity* ids = nullptr;
		void* arrays [ LATHE_QUERY_TERMS ] = { };

	};

	enum class sound_act : int32_t {

		PLAY,
		BUS_GAIN,
		BUS_MUTE,
		EFFECT,
		EFFECT_ENABLE,
		MUSIC,
		MOOD,
		PLAY_AT,
		CHOOSE,
		SCORE,
		SCORE_END,
		PART,
		LAYER,
		HIT,
		TUNE,
		VALUE,
		HEADPHONES,
		LATENCY_TEST,
		LATENCY_TAP,
		LATENCY_END,
		LATENCY_SET

	};

	struct sound_request {

		sound_act act = sound_act::PLAY;
		const char* name = nullptr;
		const char* bus = nullptr;
		float value = 1.0f;
		float pitch = 1.0f;
		float seconds = 0.0f;
		const char* setting = nullptr;
		float speed = 1.0f;
		vector3d place;
		float near = 1.0f;
		float far = 40.0f;
		float walls = 0.0f;
		int64_t when = -1;

	};

	struct latency_facts {

		float system = 0.0f;
		float sound = 0.0f;
		float input = 0.0f;
		bool testing = false;
		int32_t click = -1;
		float since = 0.0f;
		int32_t taps = 0;
		float offset = 0.0f;
		float spread = 0.0f;

	};

	struct sound_facts {

		int64_t frame = 0;
		int32_t sample_rate = 0;
		int32_t bar = 0;
		double beat = 0.0;
		float tempo = 0.0f;
		char part [ 32 ] = { };
		int64_t next_beat = 0;
		int64_t next_bar = 0;
		int64_t heard = 0;
		double beat_heard = 0.0;
		latency_facts latency;

		int64_t after ( double seconds ) const {

			return frame + static_cast < int64_t > ( seconds * sample_rate );

		}

		double beat_pressed ( double seconds_ago = 0.0 ) const {

			return beat_heard - ( static_cast < double > ( latency.input ) + seconds_ago ) * static_cast < double > ( tempo ) / 60.0;

		}

	};

	enum class online_act : int32_t {

		HOST,
		JOIN,
		WATCH,
		LEAVE,
		STEADY,
		METER,
		FETCH,
		SHARE,
		LIST,
		BROWSE,
		SEEK,
		TALK,
		MUTE

	};

	struct match_wish {

		const char* kind = "";
		int32_t players = 2;
		int32_t skill = 0;
		int32_t reach = 100;
		const char* group = nullptr;
		int32_t group_players = 1;
		bool may_host = true;
		const char* level = nullptr;

	};

	struct online_request {

		online_act act = online_act::LEAVE;
		const char* address = nullptr;
		const char* password = nullptr;
		int32_t port = LATHE_ONLINE_PORT;
		bool only_here = false;
		int32_t delay = 0;
		bool shown = false;
		const char* level = nullptr;
		const char* name = nullptr;
		const char* details = nullptr;
		const match_wish* wish = nullptr;
		int32_t slot = -1;

	};

	struct listing {

		const char* code = "";
		const char* name = "";
		const char* details = "";
		const char* level = "";
		int32_t players = 0;
		int32_t most = 0;
		bool locked = false;

	};

	enum class save_act : int32_t {

		KEEP,
		OPEN,
		DROP,
		RESTORE,
		COUNT,
		FIND,
		LOOK

	};

	struct save_facts {

		const char* slot = "";
		const char* title = "";
		const char* problem = "";
		int64_t tick = 0;
		int64_t written = 0;
		int64_t size = 0;

	};

	enum class web_act : int32_t {
		ASK,
		LOOK,
		SAY,
		HEAR,
		END

	};

	enum class web_state : int32_t {

		NONE,
		WAITING,
		OPEN,
		DONE,
		FAILED

	};

	struct web_request {

		const char* address = nullptr;
		const char* method = "GET";
		const char* headers = nullptr;
		const void* body = nullptr;
		int64_t size = 0;
		bool words = false;
		const char* trusted = nullptr;
		float seconds = 30.0f;
		int64_t most = 16777216;

	};

	struct web_answer {

		web_state state = web_state::NONE;
		int32_t status = 0;
		const char* headers = "";
		const char* body = "";
		int64_t size = 0;
		bool words = false;
		const char* problem = "";

	};

	enum class seat_act : int32_t {

		ALLOWED,
		ALLOW,
		FORBID,
		REMOVE,
		VOICE

	};

	struct seat_request {

		seat_act act = seat_act::ALLOWED;
		int32_t slot = -1;
		const char* right = "";
		uint32_t talks = 1;
		uint32_t hears = 1;

	};

	struct bus_facts {

		bool heard = false;
		float level = 0.0f;
		float peak = 0.0f;
		float loudness = -100.0f;
		float loudness_short = -100.0f;
		float loudness_whole = -100.0f;
		float bands [ 24 ] = { };
		float rise = 0.0f;
		int32_t strikes = 0;
		int64_t struck = -1;

	};

	enum class microphone_act : int32_t {

		LOOK,
		OPEN,
		CLOSE,
		READ,
		HEAR,
		QUIET,
		PLAY,
		SAVE,
		NAME

	};

	struct microphone_request {

		microphone_act act = microphone_act::LOOK;
		const char* name = nullptr;
		float value = 1.0f;
		float* samples = nullptr;
		char* text = nullptr;
		int32_t room = 0;
		int32_t index = 0;

	};

	struct microphone_facts {

		bool open = false;
		int32_t channels = 0;
		int32_t sample_rate = 0;
		float level = 0.0f;
		float peak = 0.0f;
		int64_t frames = 0;

	};

	enum class osc_kind : int32_t {

		NOTHING,
		NUMBER,
		WHOLE,
		WORDS,
		SWITCH

	};

	struct osc_value {

		osc_kind kind = osc_kind::NOTHING;
		float number = 0.0f;
		int32_t whole = 0;
		int32_t words = 0;

	};

	struct osc_message {

		char address [ LATHE_OSC_ADDRESS_MOST ] = { };
		osc_value values [ LATHE_OSC_VALUES_MOST ];
		int32_t count = 0;
		char words [ LATHE_OSC_WORDS_MOST ] = { };

		osc_message ( ) = default;

		explicit osc_message ( const char* where ) {

			for ( int32_t i = 0; i + 1 < LATHE_OSC_ADDRESS_MOST && where [ i ]; i++ )
				address [ i ] = where [ i ];

		}

		bool is ( const char* where ) const {

			int32_t i = 0;

			while ( address [ i ] && address [ i ] == where [ i ] )
				i++;

			return address [ i ] == where [ i ];

		}

		osc_message& add ( float number ) {

			if ( count < LATHE_OSC_VALUES_MOST )
				values [ count++ ] = { osc_kind::NUMBER, number, static_cast < int32_t > ( number ), 0 };

			return *this;

		}

		osc_message& add_whole ( int32_t whole ) {

			if ( count < LATHE_OSC_VALUES_MOST )
				values [ count++ ] = { osc_kind::WHOLE, static_cast < float > ( whole ), whole, 0 };

			return *this;

		}

		float number ( int32_t index ) const {

			return index >= 0 && index < count ? values [ index ].number : 0.0f;

		}

		const char* text ( int32_t index ) const {

			return index >= 0 && index < count && values [ index ].kind == osc_kind::WORDS ? words + values [ index ].words : "";

		}

	};

	enum class osc_act : int32_t {

		LISTEN,
		READ,
		SEND,
		CLOSE

	};

	struct osc_request {

		osc_act act = osc_act::LISTEN;
		int32_t port = 0;
		bool network = false;
		const char* to = nullptr;
		const osc_message* from = nullptr;
		osc_message* into = nullptr;

	};

	enum class ui_kind : int32_t {

		END,
		PANEL,
		ROW,
		COLUMN,
		GRID,
		SCROLLER,
		SPACE,
		LABEL,
		BUTTON,
		CHECK,
		SLIDER,
		FIELD,
		PICTURE,
		PROGRESS,
		SCREEN,
		CONTROL,
		CONTROLS,
		THUMB_STICK,
		THUMB_BUTTON

	};

	enum class ui_verb : int32_t {

		PUSH,
		POP,
		TOP,
		BACK,
		DEPTH,
		RESET

	};

	enum class ui_property : int32_t {

		SIZE,
		GROW,
		ALIGN,
		GAP,
		PADDING,
		ANCHOR,
		STRETCH,
		BLEED,
		ENABLED

	};

	enum class ui_anchor : int32_t {

		TOP_LEFT,
		TOP,
		TOP_RIGHT,
		LEFT,
		CENTER,
		RIGHT,
		BOTTOM_LEFT,
		BOTTOM,
		BOTTOM_RIGHT

	};

	enum class ui_align : int32_t {

		START,
		CENTER,
		END,
		STRETCH

	};

	struct ui_item {

		ui_kind kind = ui_kind::LABEL;
		int32_t index = 0;
		const char* key = nullptr;
		const char* words = nullptr;
		float value = 0.0f;
		float least = 0.0f;
		float most = 1.0f;
		float width = 0.0f;
		float height = 0.0f;
		char* edit = nullptr;
		int32_t edit_size = 0;

	};

	struct ui_argument {

		double number = 0.0;
		const char* words = nullptr;
		bool whole = false;

		ui_argument ( ) = default;

		ui_argument ( int32_t value ) : number ( static_cast < double > ( value ) ), whole ( true ) {

		}

		ui_argument ( uint32_t value ) : number ( static_cast < double > ( value ) ), whole ( true ) {

		}

		ui_argument ( int64_t value ) : number ( static_cast < double > ( value ) ), whole ( true ) {

		}

		ui_argument ( float value ) : number ( static_cast < double > ( value ) ) {

		}

		ui_argument ( double value ) : number ( value ) {

		}

		ui_argument ( const char* value ) : words ( value ) {

		}

	};

	enum class report_level : uint8_t {

		DETAIL,
		NOTE,
		WARNING,
		FAULT

	};

	enum class report_kind : uint8_t {

		NOTHING,
		SWITCH,
		WHOLE,
		NATURAL,
		SINGLE,
		NUMBER,
		WORDS,
		TEXT,
		ENTITY,
		PLACE

	};

	struct report_value {

		report_kind kind = report_kind::NOTHING;
		int32_t count = 0;
		int64_t whole = 0;
		double number = 0.0;
		const char* words = nullptr;
		text kept;
		entity which;
		double place [ 3 ] = { 0.0, 0.0, 0.0 };

		report_value ( ) = default;

		report_value ( bool value ) : kind ( report_kind::SWITCH ), whole ( value ? 1 : 0 ) {

		}

		report_value ( int32_t value ) : kind ( report_kind::WHOLE ), whole ( value ) {

		}

		report_value ( uint32_t value ) : kind ( report_kind::WHOLE ), whole ( value ) {

		}

		report_value ( int64_t value ) : kind ( report_kind::WHOLE ), whole ( value ) {

		}

		report_value ( uint64_t value ) : kind ( report_kind::NATURAL ), whole ( static_cast < int64_t > ( value ) ) {

		}

		report_value ( float value ) : kind ( report_kind::SINGLE ), number ( static_cast < double > ( value ) ) {

		}

		report_value ( double value ) : kind ( report_kind::NUMBER ), number ( value ) {

		}

		report_value ( const char* value ) : kind ( report_kind::WORDS ), words ( value ) {

		}

		report_value ( const text& value ) : kind ( report_kind::TEXT ), kept ( value ) {

		}

		report_value ( entity value ) : kind ( report_kind::ENTITY ), which ( value ) {

		}

		report_value ( const vector2& value ) : kind ( report_kind::PLACE ), count ( 2 ), place { static_cast < double > ( value.x ), static_cast < double > ( value.y ), 0.0 } {

		}

		report_value ( const vector3& value ) : kind ( report_kind::PLACE ), count ( 3 ), place { static_cast < double > ( value.x ), static_cast < double > ( value.y ), static_cast < double > ( value.z ) } {

		}

		report_value ( const vector2d& value ) : kind ( report_kind::PLACE ), count ( 2 ), place { value.x, value.y, 0.0 } {

		}

		report_value ( const vector3d& value ) : kind ( report_kind::PLACE ), count ( 3 ), place { value.x, value.y, value.z } {

		}

	};

	struct ui_result {

		bool clicked = false;
		bool changed = false;
		bool hovered = false;
		bool pressed = false;
		bool focused = false;
		float value = 0.0f;

	};

	struct engine;

	struct random_stream;

	struct context {

		const engine* calls = nullptr;
		void* self = nullptr;
		uint32_t position = 0;

	};

	struct field_info {

		const char* name = "";
		field_kind kind = field_kind::INT32;
		int32_t offset = 0;
		int32_t count = 1;
		int32_t record = -1;
		const char* was = "";
		uint8_t replicate = 0;
		float step = 0.0f;
		const char* choices = "";
		field_kind item = field_kind::BUFFER;
		int32_t item_record = -1;
		bool keyed = false;

	};

	struct older {

		int32_t version = 1;
		double ( *ask ) ( const void* self, const char* field, int32_t index, bool* has ) = nullptr;
		const void* self = nullptr;

		bool has ( const char* field, int32_t index = 0 ) const {

			bool found = false;

			ask ( self, field, index, &found );

			return found;

		}

		double number ( const char* field, double otherwise = 0.0, int32_t index = 0 ) const {

			bool found = false;
			double value = ask ( self, field, index, &found );

			return found ? value : otherwise;

		}

		bool truth ( const char* field, bool otherwise = false, int32_t index = 0 ) const {

			return number ( field, otherwise ? 1.0 : 0.0, index ) != 0.0;

		}

	};

	struct type_info {

		const char* name = "";
		int32_t size = 0;
		int32_t align = 1;
		type_role role = type_role::COMPONENT;
		type_clock clock = type_clock::TICK;
		bool interpolated = false;
		const field_info* fields = nullptr;
		int32_t field_count = 0;
		const void* defaults = nullptr;
		bool replicated = false;
		net_flow flow = net_flow::NONE;
		bool unreliable = false;
		bool guessed = false;
		const char* needs = nullptr;
		const char* rows = nullptr;
		const char* was = nullptr;
		int32_t version = 1;
		void ( *upgrade ) ( const older& from, void* now ) = nullptr;
		type_told told = type_told::NOTHING;
		int32_t of = -1;

	};

	struct query_info {

		const int32_t* types = nullptr;
		const access* accesses = nullptr;
		int32_t count = 0;

	};

	struct system_info {

		const char* name = "";
		phase when = phase::TICK;
		void ( *run ) ( context& at ) = nullptr;
		const int32_t* reads = nullptr;
		int32_t read_count = 0;
		const int32_t* writes = nullptr;
		int32_t write_count = 0;
		const char* const* before = nullptr;
		int32_t before_count = 0;
		const char* const* after = nullptr;
		int32_t after_count = 0;
		const query_info* queries = nullptr;
		int32_t query_count = 0;
		bool ahead = false;
		bool parallel = false;
		bool ordered = false;
		bool always = false;
		bool keeps = false;

	};

	struct sound_span {

		float* const* samples = nullptr;
		int32_t channels = 1;
		int32_t frames = 0;
		float rate = 48000.0f;
		int64_t frame = 0;
		bool ended = false;

	};

	struct block_setting {

		const char* name = "";
		int32_t offset = 0;
		float least = 0.0f;
		float most = 1.0f;

	};

	struct block_info {

		const char* name = "";
		int32_t size = 0;
		int32_t align = 1;
		int32_t channels = 1;
		const void* defaults = nullptr;
		void ( *run ) ( void* self, sound_span& span ) = nullptr;
		const block_setting* settings = nullptr;
		int32_t setting_count = 0;

	};

	enum class import_kind : int32_t {

		PICTURE,
		MODEL,
		SOUND,
		DATA

	};

	struct import_mesh {

		const char* name = "";
		const vector3* points = nullptr;
		const vector3* normals = nullptr;
		const vector2* uvs = nullptr;
		int32_t count = 0;
		const uint32_t* corners = nullptr;
		int32_t corner_count = 0;
		const char* material = "";
		const char* picture = "";
		vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };
		vector3 glow;
		float metal = 0.0f;
		float rough = 0.5f;
		bool smooth = false;

	};

	struct import_calls {

		void ( *picture ) ( void* self, int32_t width, int32_t height, const uint8_t* pixels, const float* light ) = nullptr;
		void ( *mesh ) ( void* self, const import_mesh* one ) = nullptr;
		void ( *sound ) ( void* self, int32_t channels, int32_t rate, const float* samples, int64_t frames ) = nullptr;
		void ( *data ) ( void* self, const void* bytes, int64_t size ) = nullptr;
		void ( *fail ) ( void* self, const char* words, int32_t line ) = nullptr;
		int32_t ( *number ) ( const char* letters, int32_t size, double* out ) = nullptr;

	};

	struct import_word {

		char letters [ LATHE_IMPORT_WORD_MOST ] = { };

		const char* get ( ) const {

			return letters;

		}

	};

	struct import_words {

		const import_calls* calls = nullptr;
		const char* at = "";
		const char* end = at;
		int32_t line = 1;
		bool begun = false;

		bool next ( ) {

			while ( begun && at < end && *at != '\n' )
				at++;

			begun = true;

			while ( !done ( ) || at < end ) {

				if ( *at != '\n' )
					return true;

				at++;
				line++;

			}

			return false;

		}

		bool done ( ) {

			while ( at < end && ( *at == ' ' || *at == '\t' || *at == '\r' ) )
				at++;

			return at >= end || *at == '\n';

		}

		bool word ( import_word& out ) {

			int32_t size = 0;

			if ( done ( ) )
				return false;

			bool quoted = *at == '"';

			for ( at += quoted ? 1 : 0; at < end && *at != '\n' && *at != '\r' && ( quoted ? *at != '"' : *at != ' ' && *at != '\t' ); at++ ) {

				if ( size >= LATHE_IMPORT_WORD_MOST - 1 )
					return false;

				out.letters [ size++ ] = *at;

			}

			at += quoted && at < end && *at == '"' ? 1 : 0;
			out.letters [ size ] = 0;

			return true;

		}

		bool is ( const char* wanted ) {

			const char* from = done ( ) ? end : at;

			while ( from < end && *wanted && *from == *wanted ) {

				from++;
				wanted++;

			}

			if ( done ( ) || *wanted || ( from < end && *from != ' ' && *from != '\t' && *from != '\r' && *from != '\n' ) )
				return false;

			at = from;

			return true;

		}

		bool number ( double& out ) {

			done ( );

			const char* until = at;

			while ( until < end && *until != ' ' && *until != '\t' && *until != '\r' && *until != '\n' && *until != ',' )
				until++;

			int32_t size = static_cast < int32_t > ( until - at );

			if ( size < 1 || calls->number ( at, size, &out ) != size )
				return false;

			at = until + ( until < end && *until == ',' ? 1 : 0 );

			return true;

		}

		bool number ( float& out ) {

			double read = 0.0;

			if ( !number ( read ) )
				return false;

			out = static_cast < float > ( read );

			return true;

		}

		bool number ( int32_t& out ) {

			double read = 0.0;

			if ( !number ( read ) || read < -2147483648.0 || read > 2147483647.0 || static_cast < double > ( static_cast < int32_t > ( read ) ) != read )
				return false;

			out = static_cast < int32_t > ( read );

			return true;

		}

		bool number ( vector2& out ) {

			return number ( out.x ) && number ( out.y );

		}

		bool number ( vector3& out ) {

			return number ( out.x ) && number ( out.y ) && number ( out.z );

		}

		bool number ( vector4& out ) {

			return number ( out.x ) && number ( out.y ) && number ( out.z ) && number ( out.w );

		}

	};

	struct import_source {

		const import_calls* calls = nullptr;
		const char* name = "";
		const uint8_t* bytes = nullptr;
		int64_t size = 0;

		import_words words ( ) const {

			import_words made;

			made.calls = calls;
			made.at = reinterpret_cast < const char* > ( bytes );
			made.end = made.at + size;

			return made;

		}

		template < typename type >
		bool read ( int64_t at, type& out ) const {

			int64_t wide = static_cast < int64_t > ( sizeof ( type ) );

			if ( at < 0 || wide > size || at > size - wide )
				return false;

			__builtin_memcpy ( &out, bytes + at, sizeof ( type ) );

			return true;

		}

	};

	struct import_result {

		const import_calls* calls = nullptr;
		void* self = nullptr;

		void picture ( int32_t width, int32_t height, const uint8_t* pixels ) const {

			calls->picture ( self, width, height, pixels, nullptr );

		}

		void picture ( int32_t width, int32_t height, const vector4* light ) const {

			calls->picture ( self, width, height, nullptr, light ? &light->x : nullptr );

		}

		void mesh ( const import_mesh& one ) const {

			calls->mesh ( self, &one );

		}

		void sound ( int32_t channels, int32_t rate, const float* samples, int64_t frames ) const {

			calls->sound ( self, channels, rate, samples, frames );

		}

		void data ( const void* bytes, int64_t size ) const {

			calls->data ( self, bytes, size );

		}

		void fail ( const char* words, int32_t line = 0 ) const {

			calls->fail ( self, words, line );

		}

	};

	struct importer_info {

		const char* ending = "";
		import_kind kind = import_kind::DATA;
		uint64_t stamp = 0;
		void ( *run ) ( const import_source& from, import_result& into ) = nullptr;

	};

	struct registry {
		const engine* calls = nullptr;
		void* self = nullptr;

	};

	enum class pattern_stand : uint8_t {

		AS_SAVED,
		AT,
		AT_TURNED,
		FLAT

	};

	struct pattern_spot {

		pattern_stand stand = pattern_stand::AS_SAVED;
		vector3d at;
		quaternion turned;
		float angle = 0.0f;

	};

	struct control {

		float x = 0.0f;
		float y = 0.0f;
		bool held = false;
		bool pressed = false;

	};

	enum pad_button : uint32_t {

		PAD_SOUTH,
		PAD_EAST,
		PAD_WEST,
		PAD_NORTH,
		PAD_LEFT_SHOULDER,
		PAD_RIGHT_SHOULDER,
		PAD_LEFT_TRIGGER,
		PAD_RIGHT_TRIGGER,
		PAD_SELECT,
		PAD_START,
		PAD_HOME,
		PAD_LEFT_STICK,
		PAD_RIGHT_STICK,
		PAD_UP,
		PAD_DOWN,
		PAD_LEFT,
		PAD_RIGHT,
		PAD_TOUCHPAD,
		PAD_SHARE,
		PAD_MUTE,
		PAD_PADDLE_1,
		PAD_PADDLE_2,
		PAD_PADDLE_3,
		PAD_PADDLE_4,
		PAD_EXTRA

	};

	enum pad_axis : uint32_t {

		PAD_AXIS_LEFT_X,
		PAD_AXIS_LEFT_Y,
		PAD_AXIS_RIGHT_X,
		PAD_AXIS_RIGHT_Y,
		PAD_AXIS_LEFT_TRIGGER,
		PAD_AXIS_RIGHT_TRIGGER,
		PAD_AXIS_STEER,
		PAD_AXIS_THROTTLE,
		PAD_AXIS_BRAKE,
		PAD_AXIS_CLUTCH,
		PAD_AXIS_TWIST,
		PAD_AXIS_SLIDER,
		PAD_AXES

	};

	enum pad_make : uint32_t {

		PAD_PLAIN,
		PAD_XBOX,
		PAD_DUALSHOCK,
		PAD_DUALSENSE,
		PAD_SWITCH,
		PAD_JOYCON_LEFT,
		PAD_JOYCON_RIGHT

	};

	struct pad_finger {

		bool down = false;
		int32_t number = 0;
		vector2 at;

	};

	struct pad_look {

		bool connected = false;
		bool charging = false;
		pad_make make = PAD_PLAIN;
		uint64_t buttons = 0;
		float axes [ PAD_AXES ] = { };
		vector3 turn;
		vector3 push;
		pad_finger fingers [ 2 ];
		float battery = -1.0f;

		bool down ( uint32_t button ) const {

			return button < 64 && ( buttons >> button & 1u ) != 0;

		}

	};

	struct screen_finger {

		uint32_t number = 0;
		float pressure = 0.0f;
		vector2 at;
		vector2 from;

	};

	struct screen_pen {

		bool present = false;
		bool down = false;
		bool button = false;
		bool eraser = false;
		float pressure = 0.0f;
		float twist = 0.0f;
		vector2 at;
		vector2 lean;

	};

	struct screen_look {

		bool touched = false;
		uint32_t count = 0;
		screen_finger fingers [ LATHE_FINGERS ];
		screen_pen pen;

	};

	enum phone_sense : uint32_t {

		PHONE_PLACE,
		PHONE_HEADING,
		PHONE_SENSES

	};

	enum phone_answer : uint32_t {

		PHONE_NONE,
		PHONE_ASKING,
		PHONE_REFUSED,
		PHONE_KNOWN

	};

	struct phone_place {

		phone_answer answer = PHONE_NONE;
		double latitude = 0.0;
		double longitude = 0.0;
		float within = 0.0f;
		float height = 0.0f;
		float age = 0.0f;

	};

	struct phone_heading {

		phone_answer answer = PHONE_NONE;
		float degrees = 0.0f;

	};

	struct phone_look {

		phone_place place;
		phone_heading heading;

	};

	enum trigger_feel : uint32_t {

		TRIGGER_LOOSE,
		TRIGGER_STIFF,
		TRIGGER_SNAP,
		TRIGGER_BUZZ

	};

	struct pad_trigger {

		bool right = true;
		trigger_feel feel = TRIGGER_LOOSE;
		float from = 0.0f;
		float to = 1.0f;
		float strength = 1.0f;
		float rate = 30.0f;
		int32_t pad = -1;

	};

	struct pad_force {

		float push = 0.0f;
		float center = 0.0f;
		float drag = 0.0f;
		int32_t pad = -1;

	};

	struct pad_shake {

		float low = 0.0f;
		float high = 0.0f;
		float seconds = 0.0f;
		int32_t pad = -1;
		bool fade = true;

	};

	struct engine {

		uint32_t version = LATHE_SDK_VERSION;
		int32_t ( *type_add ) ( registry* into, const type_info* info ) = nullptr;
		int32_t ( *type_find ) ( registry* into, const char* name ) = nullptr;
		int32_t ( *system_add ) ( registry* into, const system_info* info ) = nullptr;
		bool ( *chunk_next ) ( context* at, int32_t query, int32_t* walk, chunk_view* out ) = nullptr;
		void* ( *resource ) ( context* at, int32_t type, bool write ) = nullptr;
		entity ( *create ) ( context* at, const int32_t* types, int32_t count ) = nullptr;
		void ( *destroy ) ( context* at, entity which ) = nullptr;
		void ( *add ) ( context* at, entity which, int32_t type, const void* bytes, int32_t size ) = nullptr;
		void ( *remove ) ( context* at, entity which, int32_t type ) = nullptr;
		void ( *set ) ( context* at, entity which, int32_t type, const void* bytes, int32_t size ) = nullptr;
		void ( *emit ) ( context* at, int32_t type, const void* bytes, int32_t size ) = nullptr;
		const void* ( *events ) ( context* at, int32_t type, int32_t* count ) = nullptr;
		void ( *draw_shape ) ( context* at, const shape* one ) = nullptr;
		void ( *draw_line ) ( context* at, float x0, float y0, float x1, float y1, float width, const float* color ) = nullptr;
		float ( *draw_text ) ( context* at, const char* words, float size, float x, float y, align how, const float* color ) = nullptr;
		void ( *draw_push ) ( context* at, const float* affine ) = nullptr;
		void ( *draw_pop ) ( context* at ) = nullptr;
		void ( *sound_play ) ( context* at, const char* name, float volume, float pitch ) = nullptr;
		float ( *sine ) ( float value ) = nullptr;
		float ( *cosine ) ( float value ) = nullptr;
		float ( *arc_tangent ) ( float y, float x ) = nullptr;
		bool ( *ui_add ) ( context* at, const ui_item* item, ui_result* out ) = nullptr;
		void ( *ui_set ) ( context* at, ui_property what, const float* values, int32_t count ) = nullptr;
		bool ( *ui_press ) ( context* at, const char* action ) = nullptr;
		bool ( *ui_style ) ( context* at, const char* name ) = nullptr;
		int32_t ( *ui_stack ) ( context* at, ui_verb verb, const char* name ) = nullptr;
		const char* ( *ui_say ) ( context* at, const char* key, const ui_argument* given, int32_t given_count, bool counted, int64_t amount ) = nullptr;
		const char* ( *ui_language ) ( context* at, const char* code ) = nullptr;
		void ( *sound_ask ) ( context* at, const sound_request* request ) = nullptr;
		void ( *random_start ) ( context* at, const entity* one, random_stream* out ) = nullptr;
		void ( *online_ask ) ( context* at, const online_request* request ) = nullptr;
		bool ( *seat_ask ) ( context* at, const seat_request* request ) = nullptr;
		void ( *replay_mark ) ( context* at, const char* name, float before, float after ) = nullptr;
		uint64_t ( *asset_find ) ( context* at, const char* path ) = nullptr;
		const char* ( *asset_path ) ( context* at, uint64_t key ) = nullptr;
		bool ( *ray_cast_parts ) ( context* at, const part_ray* ray, part_hit* out ) = nullptr;
		const char* ( *online_code ) ( context* at ) = nullptr;
		int32_t ( *online_listings ) ( context* at, const listing** out ) = nullptr;
		bool ( *online_speaking ) ( context* at, int32_t slot ) = nullptr;
		bool ( *web_ask ) ( context* at, web_act act, int32_t* number, const web_request* request, web_answer* out ) = nullptr;
		int32_t ( *microphone_ask ) ( context* at, const microphone_request* request, microphone_facts* facts ) = nullptr;
		void ( *sound_look ) ( context* at, sound_facts* facts ) = nullptr;
		void ( *bus_look ) ( context* at, const char* bus, bus_facts* facts ) = nullptr;
		int32_t ( *block_add ) ( registry* into, const block_info* info ) = nullptr;
		int32_t ( *osc_ask ) ( context* at, const osc_request* request ) = nullptr;
		void ( *report_say ) ( context* at, report_level level, const char* words, const report_value* given, int32_t count ) = nullptr;
		int32_t ( *probe_find ) ( context* at, const probe* what, hit* hits, passage* passages, int32_t most ) = nullptr;
		void ( *probe_many ) ( context* at, const probe* list, int32_t count, hit* hits ) = nullptr;
		uint32_t ( *asset_ask ) ( context* at, uint64_t key, asset_verb verb ) = nullptr;
		const uint8_t* ( *asset_read ) ( context* at, uint64_t key, int64_t* size ) = nullptr;
		const void* ( *rows_look ) ( context* at, int32_t type, int32_t* count ) = nullptr;
		int32_t ( *rows_find ) ( context* at, int32_t type, const char* key ) = nullptr;
		const char* ( *rows_key ) ( context* at, int32_t type, int32_t index ) = nullptr;
		int32_t ( *importer_add ) ( registry* into, const importer_info* info ) = nullptr;

		int64_t ( *part_ask ) ( context* at, const char* name, part_verb verb ) = nullptr;
		entity ( *place ) ( context* at, const char* pattern, const pattern_spot* where ) = nullptr;
		void ( *turn ) ( context* at, entity which, bool on ) = nullptr;
		void ( *attach ) ( context* at, entity child, entity parent, bool stay ) = nullptr;
		void ( *family_look ) ( context* at, entity which, family_facts* facts ) = nullptr;
		void ( *family_place ) ( context* at, entity which, placed* out ) = nullptr;
		int32_t ( *tag_find ) ( context* at, const char* name ) = nullptr;
		bool ( *tag_has ) ( context* at, entity which, int32_t tag ) = nullptr;
		bool ( *tag_next ) ( context* at, int32_t tag, int32_t* walk, chunk_view* out ) = nullptr;
		const void* ( *kept_look ) ( context* at, const void* handle, int32_t* size ) = nullptr;
		void* ( *kept_room ) ( context* at, void* handle, int32_t size ) = nullptr;
		bool ( *open_scene ) ( context* at, const char* scene ) = nullptr;
		bool ( *save_ask ) ( context* at, save_act act, const char* slot, const char* title, int32_t* number, save_facts* out ) = nullptr;

		void ( *control_context ) ( context* at, const char* name, bool on ) = nullptr;
		bool ( *control_read ) ( context* at, const char* action, int32_t player, control* out ) = nullptr;
		void ( *control_shake ) ( context* at, const pad_shake* one ) = nullptr;
		bool ( *control_down ) ( context* at, const char* name, bool mouse ) = nullptr;
		bool ( *control_pad ) ( context* at, int32_t pad, pad_look* out ) = nullptr;
		void ( *control_light ) ( context* at, const vector3* color, int32_t pad ) = nullptr;
		void ( *control_trigger ) ( context* at, const pad_trigger* one ) = nullptr;
		int32_t ( *control_seat ) ( context* at, int32_t player, bool leave ) = nullptr;
		void ( *control_screen ) ( context* at, screen_look* out ) = nullptr;
		void ( *control_force ) ( context* at, const pad_force* one ) = nullptr;
		void ( *control_phone ) ( context* at, uint32_t which, phone_look* out ) = nullptr;
		void ( *fill ) ( context* at, entity which, int32_t type, int32_t field_offset, const void* bytes, int32_t size ) = nullptr;
		const void* ( *filled ) ( context* at, uint32_t slot, uint32_t generation, int32_t* size ) = nullptr;

	};

	extern const engine* engine_calls;

	inline float sqrt ( float value ) {

		return __builtin_sqrtf ( value );

	}

	inline float abs ( float value ) {

		return value < 0.0f ? -value : value;

	}

	inline float min ( float a, float b ) {

		return a < b ? a : b;

	}

	inline float max ( float a, float b ) {

		return a > b ? a : b;

	}

	inline int32_t min ( int32_t a, int32_t b ) {

		return a < b ? a : b;

	}

	inline int32_t max ( int32_t a, int32_t b ) {

		return a > b ? a : b;

	}

	inline float clamp ( float value, float low, float high ) {

		return value < low ? low : value > high ? high : value;

	}

	inline float sin ( float value ) {

		return engine_calls->sine ( value );

	}

	inline float cos ( float value ) {

		return engine_calls->cosine ( value );

	}

	inline float atan2 ( float y, float x ) {

		return engine_calls->arc_tangent ( y, x );

	}

	inline float turn_between ( float from, float to ) {

		float turn = to - from;

		return turn > LATHE_PI ? turn - 2.0f * LATHE_PI : turn < -LATHE_PI ? turn + 2.0f * LATHE_PI : turn;

	}

	inline float curve_slope ( float before, float after, float width_before, float width_after ) {

		if ( before * after <= 0.0f )
			return 0.0f;

		float weight_before = 2.0f * width_after + width_before;
		float weight_after = width_after + 2.0f * width_before;

		return ( weight_before + weight_after ) / ( weight_before / before + weight_after / after );

	}

	inline float curve_level ( const curve& from, float at ) {

		int32_t count = from.keys > 8 ? 8 : static_cast < int32_t > ( from.keys );
		int32_t order [ 8 ] = { };

		if ( count == 0 )
			return 1.0f;

		for ( int32_t i = 0; i < count; i++ ) {

			int32_t j = i;

			for ( ; j > 0 && from.at [ order [ j - 1 ] ] > from.at [ i ]; j-- )
				order [ j ] = order [ j - 1 ];

			order [ j ] = i;

		}

		if ( at <= from.at [ order [ 0 ] ] )
			return from.level [ order [ 0 ] ];

		if ( at >= from.at [ order [ count - 1 ] ] )
			return from.level [ order [ count - 1 ] ];

		int32_t k = 0;

		while ( k + 2 < count && at >= from.at [ order [ k + 1 ] ] )
			k++;

		float widths [ 3 ] = { };
		float rises [ 3 ] = { };

		for ( int32_t i = 0; i < 3; i++ ) {

			int32_t left = k + i - 1;

			if ( left < 0 || left + 1 >= count )
				continue;

			widths [ i ] = max ( from.at [ order [ left + 1 ] ] - from.at [ order [ left ] ], 1e-6f );
			rises [ i ] = ( from.level [ order [ left + 1 ] ] - from.level [ order [ left ] ] ) / widths [ i ];

		}

		float start = k > 0 ? curve_slope ( rises [ 0 ], rises [ 1 ], widths [ 0 ], widths [ 1 ] ) : rises [ 1 ];
		float end = k + 2 < count ? curve_slope ( rises [ 1 ], rises [ 2 ], widths [ 1 ], widths [ 2 ] ) : rises [ 1 ];
		float low = from.level [ order [ k ] ];
		float high = from.level [ order [ k + 1 ] ];
		float t = ( at - from.at [ order [ k ] ] ) / widths [ 1 ];
		float square = t * t;
		float cube = square * t;

		return ( 2.0f * cube - 3.0f * square + 1.0f ) * low + ( cube - 2.0f * square + t ) * widths [ 1 ] * start + ( 3.0f * square - 2.0f * cube ) * high + ( cube - square ) * widths [ 1 ] * end;

	}

	inline vector4 gradient_color ( const gradient& from, float at ) {

		int32_t count = from.keys > 8 ? 8 : static_cast < int32_t > ( from.keys );
		int32_t below = -1;
		int32_t above = -1;

		for ( int32_t i = 0; i < count; i++ ) {

			if ( from.at [ i ] <= at && ( below < 0 || from.at [ i ] >= from.at [ below ] ) )
				below = i;

			if ( from.at [ i ] >= at && ( above < 0 || from.at [ i ] < from.at [ above ] ) )
				above = i;

		}

		if ( below < 0 )
			below = above;

		if ( above < 0 )
			above = below;

		if ( below < 0 )
			return { 1.0f, 1.0f, 1.0f, 1.0f };

		const vector4& low = from.colors [ below ];
		const vector4& high = from.colors [ above ];
		float span = from.at [ above ] - from.at [ below ];
		float share = span > 0.0f ? clamp ( ( at - from.at [ below ] ) / span, 0.0f, 1.0f ) : 0.0f;

		return { low.x + ( high.x - low.x ) * share, low.y + ( high.y - low.y ) * share, low.z + ( high.z - low.z ) * share, low.w + ( high.w - low.w ) * share };

}

	inline uint32_t input_way ( const vector2& move, bool mirrored ) {

		int32_t across = move.x > 0.5f ? 1 : move.x < -0.5f ? -1 : 0;
		int32_t along = move.y > 0.5f ? 1 : move.y < -0.5f ? -1 : 0;

		return static_cast < uint32_t > ( 5 + ( mirrored ? -across : across ) + along * 3 );

	}

	inline bool input_toward ( uint32_t way, uint32_t digit, bool held ) {

		if ( !held || digit % 2 == 1 )
			return way == digit;

		return digit == 4 || digit == 6 ? way % 3 == digit % 3 : ( way - 1 ) / 3 == ( digit - 1 ) / 3;

	}

	template < typename given_input >
	void input_past::note ( const given_input& given, double step, bool mirrored ) {

		uint32_t way = input_way ( given.start_move, mirrored );

		for ( uint32_t i = 0; i < count; i++ )
			marks [ i ].ago += static_cast < float > ( step );

		if ( count == 0 || marks [ 0 ].way != way )
			add ( static_cast < float > ( step ), 0, way );

		for ( uint32_t e = 0; e < given.event_count && e < LATHE_INPUT_EVENTS; e++ ) {

			const input_event& one = given.events [ e ];
			uint32_t press = one.down != 0 && one.action < LATHE_INPUT_NO_ACTION ? 1u << one.action : 0u;

			way = input_way ( one.move, mirrored );

			if ( press != 0 || marks [ 0 ].way != way )
				add ( static_cast < float > ( step * ( 1.0 - one.fraction ) ), press, way );

		}

		way = input_way ( given.move, mirrored );

		if ( marks [ 0 ].way != way )
			add ( 0.0f, 0, way );

	}

	inline bool input_past::pressed ( uint32_t action, float within ) {

		return entered ( "", action, within );

	}

	inline bool input_past::entered ( const char* motion, uint32_t action, float within, float pace, float charge ) {

		uint32_t bit = action < LATHE_INPUT_NO_ACTION ? 1u << action : 0u;

		if ( bit == 0 && count > 0 && led ( motion, 0, 0.0f, pace, charge ) ) {

			count = 1;

			return true;

		}

		for ( uint32_t i = 0; i < count && marks [ i ].ago <= within; i++ ) {

			if ( ( marks [ i ].pressed & bit ) == 0 || !led ( motion, i, marks [ i ].ago, pace, charge ) )
				continue;

			marks [ i ].pressed &= ~bit;

			return true;

		}

		return false;

	}

	inline void input_past::add ( float ago, uint32_t pressed, uint32_t way ) {

		if ( count == LATHE_INPUT_MARKS && marks [ count - 1 ].way == marks [ count - 2 ].way )
			marks [ count - 2 ].ago = marks [ count - 1 ].ago;

		count = count < LATHE_INPUT_MARKS ? count + 1 : LATHE_INPUT_MARKS;

		for ( uint32_t i = count - 1; i > 0; i-- )
			marks [ i ] = marks [ i - 1 ];

		marks [ 0 ] = { ago, pressed, way };

	}

	inline bool input_past::led ( const char* motion, uint32_t mark, float until, float pace, float charge ) const {

		float next = until;
		int32_t at = 0;

		while ( motion [ at ] != 0 )
			at++;

		while ( at > 0 ) {

			bool held = motion [ --at ] == ']' && at >= 2 && motion [ at - 2 ] == '[';
			uint32_t digit = static_cast < uint32_t > ( motion [ held ? at - 1 : at ] - '0' );

			at -= held ? 2 : 0;

			if ( digit < 1 || digit > 9 )
				return false;

			while ( mark < count && !input_toward ( marks [ mark ].way, digit, held ) )
				until = marks [ mark++ ].ago;

			if ( mark == count )
				return false;

			while ( mark + 1 < count && input_toward ( marks [ mark + 1 ].way, digit, held ) )
				mark++;

			float began = marks [ mark++ ].ago;

			if ( until - next > pace || ( held ? began - until < charge : at > 0 && began - until > pace ) )
				return false;

			next = began;
			until = began;

		}

		return true;

	}

	struct stretch {

		float from = 0.0f;
		float to = 0.0f;
		float seconds = 0.0f;
		vector2 move;
		vector2 aim;
		vector2 aim_to;
		uint32_t buttons = 0;
		uint32_t pressed = 0;
		uint32_t released = 0;

		vector2 aim_at ( float part ) const {

			return { aim.x + turn_between ( aim.x, aim_to.x ) * part, aim.y + ( aim_to.y - aim.y ) * part };

		}

	};

	struct stretch_walk {

		const input_event* events = nullptr;
		uint32_t count = 0;
		uint32_t at = 0;
		double step = 0.0;
		int32_t piece = 0;
		int32_t pieces = 1;
		vector2 aim_end;
		stretch whole;

		void enter ( ) {

			bool last = at >= count;

			whole.to = last ? 1.0f : events [ at ].fraction;
			whole.aim_to = last ? aim_end : events [ at ].aim;

			double seconds = static_cast < double > ( whole.to - whole.from ) * step;
			bool turning = whole.aim.x != whole.aim_to.x || whole.aim.y != whole.aim_to.y;

			whole.seconds = static_cast < float > ( seconds );
			piece = 0;
			pieces = turning ? static_cast < int32_t > ( seconds / LATHE_STRETCH_TURNING ) + 1 : 1;

		}

		stretch operator * ( ) const {

			if ( pieces == 1 )
				return whole;

			stretch part = whole;
			float share = 1.0f / static_cast < float > ( pieces );
			float begin = share * static_cast < float > ( piece );
			float end = piece + 1 == pieces ? 1.0f : share * static_cast < float > ( piece + 1 );

			part.from = whole.from + ( whole.to - whole.from ) * begin;
			part.to = whole.from + ( whole.to - whole.from ) * end;
			part.seconds = whole.seconds * share;
			part.aim = whole.aim_at ( begin );
			part.aim_to = whole.aim_at ( end );

			if ( piece > 0 ) {

				part.pressed = 0;
				part.released = 0;

			}

			return part;

		}

		stretch_walk& operator ++ ( ) {

			if ( ++piece < pieces )
				return *this;

			if ( at < count ) {

				const input_event& change = events [ at ];
				uint32_t bit = change.action < LATHE_INPUT_NO_ACTION ? 1u << change.action : 0u;

				whole.pressed = change.down != 0 ? bit : 0u;
				whole.released = change.down != 0 ? 0u : bit;
				whole.buttons = ( whole.buttons | whole.pressed ) & ~whole.released;
				whole.move = change.move;
				whole.aim = change.aim;
				whole.from = change.fraction;

			}

			at++;

			if ( at <= count )
				enter ( );

			return *this;

		}

		bool operator != ( const stretch_walk& other ) const {

			return at != other.at;

		}

	};

	struct stretches {

		stretch_walk first;

		template < typename given_input >
		stretches ( const given_input& given, double seconds ) {

			first.events = given.events;
			first.count = given.event_count < LATHE_INPUT_EVENTS ? given.event_count : LATHE_INPUT_EVENTS;
			first.step = seconds;
			first.aim_end = given.aim;
			first.whole.move = given.start_move;
			first.whole.aim = given.start_aim;
			first.whole.buttons = given.start_buttons;
			first.enter ( );

		}

		stretch_walk begin ( ) const {

			return first;

		}

		stretch_walk end ( ) const {

			stretch_walk made;

			made.at = first.count + 1;

			return made;

		}

	};

	inline void walker_steer ( walker& who, const input& given, double step, uint32_t jump, uint32_t crouch = 0, uint32_t drop = 0 ) {

		vector2 before;

		who.order_count = 0;

		for ( stretch part : stretches ( given, step ) ) {

			bool turned = part.from > 0.0f && ( part.pressed | part.released ) == 0 && part.move.x == before.x && part.move.y == before.y;

			if ( who.order_count + ( turned ? given.event_count : 0 ) >= LATHE_WALKER_ORDERS )
				continue;

			float yaw = part.aim_at ( 0.5f ).x;
			float s = sin ( yaw );
			float c = cos ( yaw );
			walker_order& made = who.orders [ who.order_count++ ];

			made.wish = { part.move.x * c - part.move.y * s, ( part.buttons & jump ? 1.0f : 0.0f ) - ( part.buttons & crouch ? 1.0f : 0.0f ), part.move.x * s + part.move.y * c };
			made.at = part.from;
			made.keys = ( part.pressed & jump ? WALKER_JUMP : 0u ) | ( part.buttons & crouch ? WALKER_CROUCH : 0u ) | ( part.buttons & drop ? WALKER_DROP : 0u );
			before = part.move;

		}

	}

	template < typename type >
	int32_t id_of ( );

	template < typename type >
	struct bare_of {

		typedef type kind;

	};

	template < typename type >
	struct bare_of < type& > {

		typedef type kind;

	};

	template < typename type >
	struct bare_of < const type > {

		typedef type kind;

	};

	template < typename type >
	struct bare_of < const type& > {

		typedef type kind;

	};

	template < size_t index, typename first, typename... rest >
	struct pick {

		typedef typename pick < index - 1, rest... >::kind kind;

	};

	template < typename first, typename... rest >
	struct pick < 0, first, rest... > {

		typedef first kind;

	};

	template < typename type >
	struct is_entity {

		enum : bool { value = false };

	};

	template < >
	struct is_entity < entity > {

		enum : bool { value = true };

	};

	template < typename... parts >
	struct row {

		void* places [ sizeof... ( parts ) ] = { };

		template < size_t index >
		typename pick < index, parts... >::kind get ( ) const {

			return *static_cast < typename bare_of < typename pick < index, parts... >::kind >::kind* > ( places [ index ] );

		}

	};

	template < typename... parts >
	struct query {

		context* at = nullptr;
		int32_t index = 0;

		struct iterator {

			context* at = nullptr;
			int32_t index = 0;
			int32_t walk [ 2 ] = { };
			chunk_view view;
			int32_t place = 0;
			bool done = true;

			void fetch ( ) {

				while ( true ) {

					if ( !at || !at->calls->chunk_next ( at, index, walk, &view ) ) {

						done = true;

						return;

					}

					if ( view.count > 0 ) {

						place = 0;
						done = false;

						return;

					}

				}

			}

			row < parts... > operator * ( ) const {

				const size_t sizes [ sizeof... ( parts ) ] = { sizeof ( typename bare_of < parts >::kind )... };
				const bool entities [ sizeof... ( parts ) ] = { is_entity < typename bare_of < parts >::kind >::value... };
				row < parts... > made;
				size_t term = 0;

				for ( size_t i = 0; i < sizeof... ( parts ); i++ ) {

					if ( entities [ i ] )
						made.places [ i ] = const_cast < entity* > ( view.ids + place );
					else
						made.places [ i ] = static_cast < char* > ( view.arrays [ term++ ] ) + sizes [ i ] * static_cast < size_t > ( place );

				}

				return made;

			}

			entity id ( ) const {

				return view.ids [ place ];

			}

			iterator& operator ++ ( ) {

				if ( ++place >= view.count )
					fetch ( );

				return *this;

			}

			bool operator != ( const iterator& other ) const {

				return done != other.done;

			}

		};

		iterator begin ( ) const {

			iterator first;

			first.at = at;
			first.index = index;
			first.fetch ( );

			return first;

		}

		iterator end ( ) const {

			return iterator ( );

		}

	};

	template < typename type >
	struct contents {

		const type* values = nullptr;
		int32_t count = 0;

		const type* begin ( ) const {

			return values;

		}

		const type* end ( ) const {

			return values + count;

		}

		const type& operator [ ] ( int32_t index ) const {

			return values [ index ];

		}

	};

	struct commands {

		context* at = nullptr;

		template < typename... types >
		entity create ( ) const {

			const int32_t ids [ sizeof... ( types ) + 1 ] = { id_of < types > ( )..., -1 };

			return at->calls->create ( at, ids, static_cast < int32_t > ( sizeof... ( types ) ) );

		}

		entity place ( const char* pattern ) const {

			const pattern_spot spot;

			return at->calls->place ( at, pattern, &spot );

		}

		entity place ( const char* pattern, vector3d where ) const {

			pattern_spot spot;

			spot.stand = pattern_stand::AT;
			spot.at = where;

			return at->calls->place ( at, pattern, &spot );

		}

		entity place ( const char* pattern, vector3d where, quaternion turned ) const {

			pattern_spot spot;

			spot.stand = pattern_stand::AT_TURNED;
			spot.at = where;
			spot.turned = turned;

			return at->calls->place ( at, pattern, &spot );

		}

		entity place ( const char* pattern, vector2d where, float angle = 0.0f ) const {

			pattern_spot spot;

			spot.stand = pattern_stand::FLAT;
			spot.at.x = where.x;
			spot.at.y = where.y;
			spot.angle = angle;

			return at->calls->place ( at, pattern, &spot );

		}

		bool open_scene ( const char* scene ) const {

			return at->calls->open_scene ( at, scene );

		}

		void destroy ( entity which ) const {

			at->calls->destroy ( at, which );

		}

		template < typename type >
		void add ( entity which, const type& value = type ( ) ) const {

			at->calls->add ( at, which, id_of < type > ( ), &value, static_cast < int32_t > ( sizeof ( type ) ) );

		}

		template < typename type >
		void remove ( entity which ) const {

			at->calls->remove ( at, which, id_of < type > ( ) );

		}

		template < typename type >
		void set ( entity which, const type& value ) const {

			at->calls->set ( at, which, id_of < type > ( ), &value, static_cast < int32_t > ( sizeof ( type ) ) );

		}

		void attach ( entity child, entity parent, bool stay = true ) const {

			at->calls->attach ( at, child, parent, stay );

		}

		void detach ( entity child, bool stay = true ) const {

			at->calls->attach ( at, child, entity ( ), stay );

		}

		void tag ( entity which, const char* name ) const {

			int32_t found = at->calls->tag_find ( at, name );

			if ( found >= 0 )
				at->calls->add ( at, which, found, nullptr, 0 );

		}

		void untag ( entity which, const char* name ) const {

			int32_t found = at->calls->tag_find ( at, name );

			if ( found >= 0 )
				at->calls->remove ( at, which, found );

		}

		void turn_off ( entity which ) const {

			at->calls->turn ( at, which, false );

		}

		void turn_on ( entity which ) const {

			at->calls->turn ( at, which, true );

		}

		template < typename type, typename part >
		void fill ( entity which, const type& of, const buffer < part >& list, const part* values, int32_t count ) const {

			int64_t offset = reinterpret_cast < const char* > ( &list ) - reinterpret_cast < const char* > ( &of );

			at->calls->fill ( at, which, id_of < type > ( ), static_cast < int32_t > ( offset ), values, count * static_cast < int32_t > ( sizeof ( part ) ) );

		}

		template < typename part >
		contents < part > read ( const buffer < part >& list ) const {

			contents < part > out;
			int32_t size = 0;

			out.values = static_cast < const part* > ( at->calls->filled ( at, list.slot, list.generation, &size ) );
			out.count = size / static_cast < int32_t > ( sizeof ( part ) );

			return out;

		}

	};

	template < typename type >
	struct events {

		context* at = nullptr;

		const type* begin ( ) const {

			int32_t count = 0;

			return static_cast < const type* > ( at->calls->events ( at, id_of < type > ( ), &count ) );

		}

		const type* end ( ) const {

			int32_t count = 0;
			const type* first = static_cast < const type* > ( at->calls->events ( at, id_of < type > ( ), &count ) );

			return first ? first + count : first;

		}

	};

	template < typename type >
	struct gained_event {

		entity who;

	};

	template < typename type >
	struct lost_event {

		entity who;
		type was;

	};

	template < typename type >
	struct gained {

		context* at = nullptr;
		int32_t queue = -1;

		const gained_event < type >* begin ( ) const {

			int32_t count = 0;

			return static_cast < const gained_event < type >* > ( at->calls->events ( at, queue, &count ) );

		}

		const gained_event < type >* end ( ) const {

			int32_t count = 0;
			const gained_event < type >* first = static_cast < const gained_event < type >* > ( at->calls->events ( at, queue, &count ) );

			return first ? first + count : first;

		}

	};

	template < typename type >
	struct lost {

		context* at = nullptr;
		int32_t queue = -1;

		const lost_event < type >* begin ( ) const {

			int32_t count = 0;

			return static_cast < const lost_event < type >* > ( at->calls->events ( at, queue, &count ) );

		}

		const lost_event < type >* end ( ) const {

			int32_t count = 0;
			const lost_event < type >* first = static_cast < const lost_event < type >* > ( at->calls->events ( at, queue, &count ) );

			return first ? first + count : first;

		}

	};

	template < typename type >
	struct rows {

		context* at = nullptr;

		int32_t count ( ) const {

			int32_t found = 0;

			at->calls->rows_look ( at, id_of < type > ( ), &found );

			return found;

		}

		const type* begin ( ) const {

			int32_t found = 0;

			return static_cast < const type* > ( at->calls->rows_look ( at, id_of < type > ( ), &found ) );

		}

		const type* end ( ) const {

			int32_t found = 0;
			const type* first = static_cast < const type* > ( at->calls->rows_look ( at, id_of < type > ( ), &found ) );

			return first ? first + found : first;

		}

		const type* find ( const char* key ) const {

			int32_t index = at->calls->rows_find ( at, id_of < type > ( ), key );

			return index >= 0 ? begin ( ) + index : nullptr;

		}

		const char* key ( const type* one ) const {

			const type* first = begin ( );

			return at->calls->rows_key ( at, id_of < type > ( ), one && first ? static_cast < int32_t > ( one - first ) : -1 );

		}

	};

	template < typename type >
	struct emit {

		context* at = nullptr;

		void operator ( ) ( const type& value ) const {

			at->calls->emit ( at, id_of < type > ( ), &value, static_cast < int32_t > ( sizeof ( type ) ) );

		}

	};

	struct draw {

		context* at = nullptr;

		void shape ( const lathe::shape& one ) const {

			at->calls->draw_shape ( at, &one );

		}

		void rectangle ( float x, float y, float width, float height, const float* color, float radius = 0.0f ) const {

			lathe::shape made;

			made.center [ 0 ] = x + width * 0.5f;
			made.center [ 1 ] = y + height * 0.5f;
			made.size [ 0 ] = width;
			made.size [ 1 ] = height;
			made.radius = radius;

			for ( int32_t i = 0; i < 4; i++ )
				made.color [ i ] = color [ i ];

			shape ( made );

		}

		void frame ( float x, float y, float width, float height, float radius, float thickness, const float* color ) const {

			lathe::shape made;

			made.center [ 0 ] = x + width * 0.5f;
			made.center [ 1 ] = y + height * 0.5f;
			made.size [ 0 ] = width;
			made.size [ 1 ] = height;
			made.radius = radius;
			made.outline = thickness;

			for ( int32_t i = 0; i < 4; i++ )
				made.color [ i ] = color [ i ];

			shape ( made );

		}

		void circle ( float x, float y, float radius, const float* color ) const {

			lathe::shape made;

			made.kind = shape_kind::ELLIPSE;
			made.center [ 0 ] = x;
			made.center [ 1 ] = y;
			made.size [ 0 ] = radius * 2.0f;
			made.size [ 1 ] = radius * 2.0f;

			for ( int32_t i = 0; i < 4; i++ )
				made.color [ i ] = color [ i ];

			shape ( made );

		}

		void glow ( float x, float y, float radius, const float* inner, const float* outer ) const {

			lathe::shape made;

			made.kind = shape_kind::ELLIPSE;
			made.center [ 0 ] = x;
			made.center [ 1 ] = y;
			made.size [ 0 ] = radius * 2.0f;
			made.size [ 1 ] = radius * 2.0f;
			made.fill = shape_fill::RADIAL;
			made.gradient [ 2 ] = radius;

			for ( int32_t i = 0; i < 4; i++ ) {

				made.color [ i ] = inner [ i ];
				made.second [ i ] = outer [ i ];

			}

			shape ( made );

		}

		void line ( float x0, float y0, float x1, float y1, float width, const float* color ) const {

			at->calls->draw_line ( at, x0, y0, x1, y1, width, color );

		}

		float text ( const char* words, float size, float x, float y, align how, const float* color ) const {

			return at->calls->draw_text ( at, words, size, x, y, how, color );

		}

		void push ( const float* affine ) const {

			at->calls->draw_push ( at, affine );

		}

		void pop ( ) const {

			at->calls->draw_pop ( at );

		}

	};

	struct file_data {

		const uint8_t* bytes = nullptr;
		int64_t size = 0;

		bool valid ( ) const {

			return bytes != nullptr;

		}

		const char* text ( ) const {

			return bytes ? reinterpret_cast < const char* > ( bytes ) : "";

		}

	};

	struct tagged {

		context* at = nullptr;
		int32_t tag = -1;

		struct iterator {

			context* at = nullptr;
			int32_t tag = -1;
			int32_t walk [ 2 ] = { };
			chunk_view view;
			int32_t place = 0;
			bool done = true;

			void fetch ( ) {

				place = 0;
				done = tag < 0 || !at->calls->tag_next ( at, tag, walk, &view );

			}

			entity operator * ( ) const {

				return view.ids [ place ];

			}

			iterator& operator ++ ( ) {

				if ( ++place >= view.count )
					fetch ( );

				return *this;

			}

			bool operator != ( const iterator& other ) const {

				return done != other.done;

			}

		};

		iterator begin ( ) const {

			iterator first;

			first.at = at;
			first.tag = tag;
			first.fetch ( );

			return first;

		}

		iterator end ( ) const {

			return iterator ( );

		}

	};

	struct tags {

		context* at = nullptr;

		bool has ( entity which, const char* name ) const {

			int32_t found = at->calls->tag_find ( at, name );

			return found >= 0 && at->calls->tag_has ( at, which, found );

		}

		tagged all ( const char* name ) const {

			return tagged { at, at->calls->tag_find ( at, name ) };

		}

		entity first ( const char* name ) const {

			for ( entity one : all ( name ) )
				return one;

			return entity ( );

		}

		int32_t count ( const char* name ) const {

			int32_t total = 0;
			int32_t found = at->calls->tag_find ( at, name );
			int32_t walk [ 2 ] = { };
			chunk_view view;

			while ( found >= 0 && at->calls->tag_next ( at, found, walk, &view ) )
				total += view.count;

			return total;

		}

	};

	template < typename type >
	struct kept_items {

		type* first = nullptr;
		int32_t size = 0;

		type* begin ( ) const {

			return first;

		}

		type* end ( ) const {

			return first + size;

		}

		type& operator [ ] ( int32_t index ) const {

			return first [ index ];

		}

		int32_t count ( ) const {

			return size;

		}

		bool empty ( ) const {

			return size == 0;

		}

	};

	struct kept {

		context* at = nullptr;

		const char* words ( const text& which ) const {

			int32_t size = 0;
			const void* bytes = at->calls->kept_look ( at, &which, &size );

			return bytes && size > 0 ? static_cast < const char* > ( bytes ) : "";

		}

		bool write ( text& which, const char* letters ) const {

			int32_t size = 1;

			while ( letters && letters [ size - 1 ] )
				size++;

			char* bytes = static_cast < char* > ( at->calls->kept_room ( at, &which, size ) );

			if ( !bytes )
				return false;

			for ( int32_t i = 0; i + 1 < size; i++ )
				bytes [ i ] = letters [ i ];

			bytes [ size - 1 ] = 0;

			return true;

		}

		template < typename type >
		kept_items < const type > items ( const buffer < type >& which ) const {

			int32_t size = 0;
			const void* bytes = at->calls->kept_look ( at, &which, &size );

			return kept_items < const type > { static_cast < const type* > ( bytes ), bytes ? size / static_cast < int32_t > ( sizeof ( type ) ) : 0 };

		}

		template < typename type >
		int32_t count ( const buffer < type >& which ) const {

			return items ( which ).size;

		}

		template < typename type >
		kept_items < type > change ( buffer < type >& which ) const {

			return resize ( which, count ( which ) );

		}

		template < typename type >
		kept_items < type > resize ( buffer < type >& which, int32_t count ) const {

			if ( count < 0 || count > 0x7fffffff / static_cast < int32_t > ( sizeof ( type ) ) )
				return kept_items < type > ( );

			void* bytes = at->calls->kept_room ( at, &which, count * static_cast < int32_t > ( sizeof ( type ) ) );

			return kept_items < type > { static_cast < type* > ( bytes ), bytes ? count : 0 };

		}

		template < typename type >
		bool insert ( buffer < type >& which, int32_t index, const type& value ) const {

			type copy = value;
			int32_t had = count ( which );

			if ( index < 0 || index > had )
				return false;

			kept_items < type > now = resize ( which, had + 1 );

			if ( now.empty ( ) )
				return false;

			for ( int32_t i = had; i > index; i-- )
				now [ i ] = now [ i - 1 ];

			now [ index ] = copy;

			return true;

		}

		template < typename type >
		bool add ( buffer < type >& which, const type& value ) const {

			return insert ( which, count ( which ), value );

		}

		template < typename type >
		bool remove ( buffer < type >& which, int32_t index ) const {

			int32_t had = count ( which );

			if ( index < 0 || index >= had )
				return false;

			kept_items < type > now = change ( which );

			if ( now.empty ( ) )
				return false;

			for ( int32_t i = index; i + 1 < had; i++ )
				now [ i ] = now [ i + 1 ];

			resize ( which, had - 1 );

			return true;

		}

		template < typename type >
		void clear ( buffer < type >& which ) const {

			at->calls->kept_room ( at, &which, 0 );

		}

		template < typename kind, typename held >
		kept_items < const map_entry < kind, held > > items ( const map < kind, held >& which ) const {

			int32_t size = 0;
			const void* bytes = at->calls->kept_look ( at, &which, &size );

			return kept_items < const map_entry < kind, held > > { static_cast < const map_entry < kind, held >* > ( bytes ), bytes ? size / static_cast < int32_t > ( sizeof ( map_entry < kind, held > ) ) : 0 };

		}

		template < typename kind, typename held >
		int32_t count ( const map < kind, held >& which ) const {

			return items ( which ).size;

		}

		template < typename kind, typename held >
		int32_t place ( const map < kind, held >& which, const typename map_given < kind >::plain& key ) const {

			kept_items < const map_entry < kind, held > > all = items ( which );
			int32_t from = 0;
			int32_t to = all.size;

			while ( from < to ) {

				int32_t middle = from + ( to - from ) / 2;

				if ( map_before ( all [ middle ].key, key ) )
					from = middle + 1;
				else
					to = middle;

			}

			return from;

		}

		template < typename kind, typename held >
		const held* find ( const map < kind, held >& which, const typename map_given < kind >::plain& key ) const {

			kept_items < const map_entry < kind, held > > all = items ( which );
			int32_t index = place ( which, key );

			return index < all.size && !map_before ( key, all [ index ].key ) ? &all [ index ].value : nullptr;

		}

		template < typename kind, typename held >
		bool has ( const map < kind, held >& which, const typename map_given < kind >::plain& key ) const {

			return find ( which, key ) != nullptr;

		}

		template < typename kind, typename held >
		bool set ( map < kind, held >& which, const typename map_given < kind >::plain& key, const typename map_given < held >::plain& value ) const {

			int32_t size = static_cast < int32_t > ( sizeof ( map_entry < kind, held > ) );
			int32_t had = count ( which );
			int32_t index = place ( which, key );
			bool known = has ( which, key );
			map_entry < kind, held > made;

			made.key = key;
			made.value = value;

			map_entry < kind, held >* all = had < 0x7fffffff / size ? static_cast < map_entry < kind, held >* > ( at->calls->kept_room ( at, &which, ( had + ( known ? 0 : 1 ) ) * size ) ) : nullptr;

			if ( !all )
				return false;

			for ( int32_t i = had; !known && i > index; i-- )
				all [ i ] = all [ i - 1 ];

			all [ index ] = made;

			return true;

		}

		template < typename kind, typename held >
		bool remove ( map < kind, held >& which, const typename map_given < kind >::plain& key ) const {

			int32_t size = static_cast < int32_t > ( sizeof ( map_entry < kind, held > ) );
			int32_t had = count ( which );
			int32_t index = place ( which, key );

			if ( !has ( which, key ) )
				return false;

			map_entry < kind, held >* all = static_cast < map_entry < kind, held >* > ( at->calls->kept_room ( at, &which, had * size ) );

			if ( !all )
				return false;

			for ( int32_t i = index; i + 1 < had; i++ )
				all [ i ] = all [ i + 1 ];

			at->calls->kept_room ( at, &which, ( had - 1 ) * size );

			return true;

		}

		template < typename kind, typename held >
		void clear ( map < kind, held >& which ) const {

			at->calls->kept_room ( at, &which, 0 );

		}

	};

	struct family {

		context* at = nullptr;

		entity parent ( entity which ) const {

			family_facts facts;

			at->calls->family_look ( at, which, &facts );

			return facts.parent;

		}

		family_facts children ( entity which ) const {

			family_facts facts;

			at->calls->family_look ( at, which, &facts );

			return facts;

		}

		entity top ( entity which ) const {

			entity highest = which;

			for ( entity above = parent ( which ); above.valid ( ); above = parent ( above ) )
				highest = above;

			return highest;

		}

		placed where ( entity which ) const {

			placed found;

			at->calls->family_place ( at, which, &found );

			return found;

		}

	};

	struct assets {

		context* at = nullptr;

		asset find ( const char* path ) const {

			return asset { at->calls->asset_find ( at, path ) };

		}

		const char* path ( asset which ) const {

			return at->calls->asset_path ( at, which.key );

		}

		asset_state load ( asset which ) const {

			return static_cast < asset_state > ( at->calls->asset_ask ( at, which.key, asset_verb::LOAD ) );

		}

		file_data read ( asset which ) const {

			file_data made;

			made.bytes = at->calls->asset_read ( at, which.key, &made.size );

			return made;

		}

		void drop ( asset which ) const {

			at->calls->asset_ask ( at, which.key, asset_verb::DROP );

		}

		asset_state state ( asset which ) const {

			return static_cast < asset_state > ( at->calls->asset_ask ( at, which.key, asset_verb::STATE ) );

		}

		bool ready ( asset which ) const {

			return state ( which ) == asset_state::READY;

		}

		int32_t left ( ) const {

			return static_cast < int32_t > ( at->calls->asset_ask ( at, 0, asset_verb::LEFT ) );

		}

	};

	struct parts {

		context* at = nullptr;

		part_state fetch ( const char* name ) const {

			return static_cast < part_state > ( at->calls->part_ask ( at, name, part_verb::FETCH ) );

		}

		part_state state ( const char* name ) const {

			return static_cast < part_state > ( at->calls->part_ask ( at, name, part_verb::STATE ) );

		}

		bool ready ( const char* name ) const {

			return state ( name ) == part_state::READY;

		}

		void stop ( const char* name ) const {

			at->calls->part_ask ( at, name, part_verb::STOP );

		}

		int64_t size ( const char* name ) const {

			return at->calls->part_ask ( at, name, part_verb::SIZE );

		}

		int64_t got ( const char* name ) const {

			return at->calls->part_ask ( at, name, part_verb::GOT );

		}

		float share ( const char* name ) const {

			int64_t whole = size ( name );

			return whole > 0 ? static_cast < float > ( static_cast < double > ( got ( name ) ) / static_cast < double > ( whole ) ) : ready ( name ) ? 1.0f : 0.0f;

		}

	};

	struct sounds {

		context* at = nullptr;

		void play ( asset sound, float volume = 1.0f, float pitch = 1.0f ) const {

			if ( sound.valid ( ) )
				play ( at->calls->asset_path ( at, sound.key ), volume, pitch );

		}

		void play ( const char* name, float volume = 1.0f, float pitch = 1.0f ) const {

			at->calls->sound_play ( at, name, volume, pitch );

		}

		void play_on ( const char* bus, asset sound, float volume = 1.0f, float pitch = 1.0f, float speed = 1.0f ) const {

			if ( sound.valid ( ) )
				play_on ( bus, at->calls->asset_path ( at, sound.key ), volume, pitch, speed );

		}

		void play_on ( const char* bus, const char* name, float volume = 1.0f, float pitch = 1.0f, float speed = 1.0f ) const {

			sound_request made;

			made.name = name;
			made.bus = bus;
			made.value = volume;
			made.pitch = pitch;
			made.speed = speed;
			ask ( made );

		}

		void play_at ( const vector3d& place, const char* name, float volume = 1.0f, float pitch = 1.0f, const char* bus = nullptr, float near = 1.0f, float far = 40.0f, float walls = 0.0f ) const {

			sound_request made;

			made.act = sound_act::PLAY_AT;
			made.place = place;
			made.name = name;
			made.value = volume;
			made.pitch = pitch;
			made.bus = bus;
			made.near = near;
			made.far = far;
			made.walls = walls;
			ask ( made );

		}

		void play_when ( int64_t frame, const char* name, float volume = 1.0f, float pitch = 1.0f, const char* bus = nullptr ) const {

			sound_request made;

			made.name = name;
			made.value = volume;
			made.pitch = pitch;
			made.bus = bus;
			made.when = frame;
			ask ( made );

		}

		sound_facts look ( ) const {

			sound_facts facts;

			if ( at->calls->sound_look )
				at->calls->sound_look ( at, &facts );

			return facts;

		}

		bus_facts listen ( const char* bus = nullptr ) const {

			bus_facts facts;

			if ( at->calls->bus_look )
				at->calls->bus_look ( at, bus, &facts );

			return facts;

		}

		void score ( const char* file, const char* part = nullptr ) const {

			sound_request made;

			made.act = sound_act::SCORE;
			made.name = file;
			made.setting = part;
			ask ( made );

		}

		void score_end ( float seconds = 0.0f ) const {

			sound_request made;

			made.act = sound_act::SCORE_END;
			made.seconds = seconds;
			ask ( made );

		}

		void part ( const char* name, const char* start = nullptr ) const {

			sound_request made;

			made.act = sound_act::PART;
			made.name = name;
			made.setting = start;
			ask ( made );

		}

		void layer ( const char* name, float decibels, float seconds = 0.0f, const char* start = nullptr ) const {

			sound_request made;

			made.act = sound_act::LAYER;
			made.name = name;
			made.value = decibels;
			made.seconds = seconds;
			made.setting = start;
			ask ( made );

		}

		void hit ( const char* name ) const {

			sound_request made;

			made.act = sound_act::HIT;
			made.name = name;
			ask ( made );

		}

		void headphones ( bool on ) const {

			sound_request made;

			made.act = sound_act::HEADPHONES;
			made.value = on ? 1.0f : 0.0f;
			ask ( made );

		}

		void latency_test ( bool silent = false, float clicks_a_minute = 90.0f ) const {

			sound_request made;

			made.act = sound_act::LATENCY_TEST;
			made.setting = silent ? "silent" : nullptr;
			made.value = clicks_a_minute;
			ask ( made );

		}

		void latency_tap ( float seconds_ago = 0.0f ) const {

			sound_request made;

			made.act = sound_act::LATENCY_TAP;
			made.seconds = seconds_ago;
			ask ( made );

		}

		void latency_end ( ) const {

			sound_request made;

			made.act = sound_act::LATENCY_END;
			ask ( made );

		}

		void latency_set ( float sound, float input ) const {

			sound_request made;

			made.act = sound_act::LATENCY_SET;
			made.value = sound;
			made.seconds = input;
			ask ( made );

		}

		void value ( const char* name, float value ) const {

			sound_request made;

			made.act = sound_act::VALUE;
			made.name = name;
			made.value = value;
			ask ( made );

		}

		void tune ( const char* block, const char* setting, float value, float seconds = 0.0f ) const {

			sound_request made;

			made.act = sound_act::TUNE;
			made.name = block;
			made.setting = setting;
			made.value = value;
			made.seconds = seconds;
			ask ( made );

		}

		void choose ( const char* name, const char* value ) const {

			sound_request made;

			made.act = sound_act::CHOOSE;
			made.name = name;
			made.setting = value;
			ask ( made );

		}

		void bus_gain ( const char* bus, float decibels, float seconds = 0.0f ) const {

			sound_request made;

			made.act = sound_act::BUS_GAIN;
			made.bus = bus;
			made.value = decibels;
			made.seconds = seconds;
			ask ( made );

		}

		void bus_mute ( const char* bus, bool mute ) const {

			sound_request made;

			made.act = sound_act::BUS_MUTE;
			made.bus = bus;
			made.value = mute ? 1.0f : 0.0f;
			ask ( made );

		}

		void effect ( const char* bus, const char* effect, const char* setting, float value, float seconds = 0.0f ) const {

			sound_request made;

			made.act = sound_act::EFFECT;
			made.bus = bus;
			made.name = effect;
			made.setting = setting;
			made.value = value;
			made.seconds = seconds;
			ask ( made );

		}

		void effect_enable ( const char* bus, const char* effect, bool enabled, float seconds = 0.0f ) const {

			sound_request made;

			made.act = sound_act::EFFECT_ENABLE;
			made.bus = bus;
			made.name = effect;
			made.value = enabled ? 1.0f : 0.0f;
			made.seconds = seconds;
			ask ( made );

		}

		void music ( const char* file, float seconds = 0.0f, const char* bus = nullptr, float volume = 1.0f ) const {

			sound_request made;

			made.act = sound_act::MUSIC;
			made.name = file;
			made.bus = bus;
			made.value = volume;
			made.seconds = seconds;
			ask ( made );

		}

		void mood ( const char* name, float seconds = -1.0f ) const {

			sound_request made;

			made.act = sound_act::MOOD;
			made.name = name;
			made.seconds = seconds;
			ask ( made );

		}

		void music_end ( float seconds = 0.0f ) const {

			music ( nullptr, seconds );

		}

		void ask ( const sound_request& request ) const {

			if ( at->calls->sound_ask )
				at->calls->sound_ask ( at, &request );

		}

		int32_t ask_microphone ( const microphone_request& request, microphone_facts* facts = nullptr ) const {

			return at->calls->microphone_ask ? at->calls->microphone_ask ( at, &request, facts ) : 0;

		}

		bool microphone_open ( const char* device = nullptr, float seconds = 10.0f ) const {

			microphone_request made;

			made.act = microphone_act::OPEN;
			made.name = device;
			made.value = seconds;

			return ask_microphone ( made ) != 0;

		}

		void microphone_close ( ) const {

			microphone_request made;

			made.act = microphone_act::CLOSE;
			ask_microphone ( made );

		}

		microphone_facts microphone_look ( ) const {

			microphone_facts facts;

			ask_microphone ( microphone_request ( ), &facts );

			return facts;

		}

		int32_t microphone_read ( float* samples, int32_t room ) const {

			microphone_request made;

			made.act = microphone_act::READ;
			made.samples = samples;
			made.room = room;

			return ask_microphone ( made );

		}

		bool microphone_hear ( const char* bus = nullptr, float volume = 1.0f ) const {

			microphone_request made;

			made.act = microphone_act::HEAR;
			made.name = bus;
			made.value = volume;

			return ask_microphone ( made ) != 0;

		}

		void microphone_quiet ( ) const {

			microphone_request made;

			made.act = microphone_act::QUIET;
			ask_microphone ( made );

		}

		bool microphone_play ( const char* bus = nullptr, float volume = 1.0f ) const {

			microphone_request made;

			made.act = microphone_act::PLAY;
			made.name = bus;
			made.value = volume;

			return ask_microphone ( made ) != 0;

		}

		bool microphone_save ( const char* file ) const {

			microphone_request made;

			made.act = microphone_act::SAVE;
			made.name = file;

			return ask_microphone ( made ) != 0;

		}

		int32_t microphone_name ( int32_t index, char* text = nullptr, int32_t room = 0 ) const {

			microphone_request made;

			made.act = microphone_act::NAME;
			made.index = index;
			made.text = text;
			made.room = room;

			return ask_microphone ( made );

		}

		bool ask_osc ( const osc_request& request ) const {

			return at->calls->osc_ask && at->calls->osc_ask ( at, &request ) != 0;

		}

		bool osc_listen ( int32_t port, bool network = false ) const {

			osc_request made;

			made.port = port;
			made.network = network;

			return ask_osc ( made );

		}

		bool osc_read ( osc_message& into ) const {

			osc_request made;

			made.act = osc_act::READ;
			made.into = &into;

			return ask_osc ( made );

		}

		bool osc_send ( const char* to, const osc_message& one ) const {

			osc_request made;

			made.act = osc_act::SEND;
			made.to = to;
			made.from = &one;

			return ask_osc ( made );

		}

		void osc_close ( ) const {

			osc_request made;

			made.act = osc_act::CLOSE;
			ask_osc ( made );

		}

	};

	struct online {

		context* at = nullptr;

		void host ( int32_t port = LATHE_ONLINE_PORT, bool only_here = false, const char* password = nullptr, const char* level = nullptr ) const {

			online_request made;

			made.act = online_act::HOST;
			made.level = level;
			made.port = port;
			made.only_here = only_here;
			made.password = password;
			ask ( made );

		}

		void join ( const char* address, const char* password = nullptr ) const {

			online_request made;

			made.act = online_act::JOIN;
			made.address = address;
			made.password = password;
			ask ( made );

		}

		void watch ( const char* address, const char* password = nullptr ) const {

			online_request made;

			made.act = online_act::WATCH;
			made.address = address;
			made.password = password;
			ask ( made );

		}

		void share ( ) const {

			online_request made;

			made.act = online_act::SHARE;
			ask ( made );

		}

		const char* code ( ) const {

			return at->calls->online_code ? at->calls->online_code ( at ) : "";

		}

		void list ( const char* name, const char* details = nullptr ) const {

			online_request made;

			made.act = online_act::LIST;
			made.name = name;
			made.details = details;
			ask ( made );

		}

		void browse ( bool shown = true ) const {

			online_request made;

			made.act = online_act::BROWSE;
			made.shown = shown;
			ask ( made );

		}

		void seek ( const match_wish& wish ) const {

			online_request made;

			made.act = online_act::SEEK;
			made.wish = &wish;
			ask ( made );

		}

		void seek_end ( ) const {

			online_request made;

			made.act = online_act::SEEK;
			ask ( made );

		}

		int32_t listings ( const listing** out ) const {

			return at->calls->online_listings ? at->calls->online_listings ( at, out ) : 0;

		}

		void fetch ( ) const {

			online_request made;

			made.act = online_act::FETCH;
			ask ( made );

		}

		void leave ( ) const {

			ask ( online_request ( ) );

		}

		void steady ( int32_t milliseconds = 0 ) const {

			online_request made;

			made.act = online_act::STEADY;
			made.delay = milliseconds;
			ask ( made );

		}

		void meter ( bool shown ) const {

			online_request made;

			made.act = online_act::METER;
			made.shown = shown;
			ask ( made );

		}

		void talk ( bool on ) const {

			online_request made;

			made.act = online_act::TALK;
			made.shown = on;
			ask ( made );

		}

		void mute ( int32_t slot, bool on = true ) const {

			online_request made;

			made.act = online_act::MUTE;
			made.slot = slot;
			made.shown = on;
			ask ( made );

		}

		bool speaking ( int32_t slot ) const {

			return at->calls->online_speaking && at->calls->online_speaking ( at, slot );

		}

		void ask ( const online_request& request ) const {

			if ( at->calls->online_ask )
				at->calls->online_ask ( at, &request );

		}

	};

	struct controls {

		context* at = nullptr;

		void context_on ( const char* name, bool on = true ) const {

			if ( at->calls->control_context )
				at->calls->control_context ( at, name, on );

		}

		control read ( const char* action, int32_t player = 0 ) const {

			control made;

			if ( at->calls->control_read )
				at->calls->control_read ( at, action, player, &made );

			return made;

		}

		void shake ( float low, float high, float seconds, bool fade = true, int32_t pad = -1 ) const {

			pad_shake made { low, high, seconds, pad, fade };

			if ( at->calls->control_shake )
				at->calls->control_shake ( at, &made );

		}

		bool key ( const char* name ) const {

			return at->calls->control_down && at->calls->control_down ( at, name, false );

		}

		bool mouse ( const char* name ) const {

			return at->calls->control_down && at->calls->control_down ( at, name, true );

		}

		pad_look pad ( int32_t which = 0 ) const {

			pad_look made;

			if ( at->calls->control_pad )
				at->calls->control_pad ( at, which, &made );

			return made;

		}

		screen_look screen ( ) const {

			screen_look made;

			if ( at->calls->control_screen )
				at->calls->control_screen ( at, &made );

			return made;

		}

		void light ( const vector3& color, int32_t pad = -1 ) const {

			if ( at->calls->control_light )
				at->calls->control_light ( at, &color, pad );

		}

		void trigger ( const pad_trigger& one ) const {

			if ( at->calls->control_trigger )
				at->calls->control_trigger ( at, &one );

		}

		void force ( const pad_force& one ) const {

			if ( at->calls->control_force )
				at->calls->control_force ( at, &one );

		}

		phone_place place ( ) const {

			phone_look made;

			if ( at->calls->control_phone )
				at->calls->control_phone ( at, PHONE_PLACE, &made );

			return made.place;

		}

		phone_heading heading ( ) const {

			phone_look made;

			if ( at->calls->control_phone )
				at->calls->control_phone ( at, PHONE_HEADING, &made );

			return made.heading;

		}

		int32_t pad_of ( int32_t player ) const {

			return at->calls->control_seat ? at->calls->control_seat ( at, player, false ) : -1;

		}

		void leave ( int32_t player ) const {

			if ( at->calls->control_seat )
				at->calls->control_seat ( at, player, true );

		}

	};

	struct replay {

		context* at = nullptr;

		void mark ( const char* name, float before = 5.0f, float after = 3.0f ) const {

			if ( at->calls->replay_mark )
				at->calls->replay_mark ( at, name, before, after );

		}

	};

	struct report {

		context* at = nullptr;

		template < typename... kinds >
		void say ( report_level level, const char* words, const kinds&... given ) const {

			const report_value values [ sizeof... ( kinds ) + 1 ] = { report_value ( given )..., report_value ( ) };

			if ( at->calls->report_say )
				at->calls->report_say ( at, level, words, values, static_cast < int32_t > ( sizeof... ( kinds ) ) );

		}

		template < typename... kinds >
		void detail ( const char* words, const kinds&... given ) const {

			say ( report_level::DETAIL, words, given... );

		}

		template < typename... kinds >
		void note ( const char* words, const kinds&... given ) const {

			say ( report_level::NOTE, words, given... );

		}

		template < typename... kinds >
		void warning ( const char* words, const kinds&... given ) const {

			say ( report_level::WARNING, words, given... );

		}

		template < typename... kinds >
		void fault ( const char* words, const kinds&... given ) const {

			say ( report_level::FAULT, words, given... );

		}

	};

	struct saves {

		context* at = nullptr;

		bool keep ( const char* slot, const char* title = "" ) const {

			return ask ( save_act::KEEP, slot, title );

		}

		bool open ( const char* slot ) const {

			return ask ( save_act::OPEN, slot, "" );

		}

		bool drop ( const char* slot ) const {

			return ask ( save_act::DROP, slot, "" );

		}

		bool restore ( const char* slot ) const {

			return ask ( save_act::RESTORE, slot, "" );

		}

		int32_t count ( ) const {

			int32_t number = 0;

			return at->calls->save_ask && at->calls->save_ask ( at, save_act::COUNT, "", "", &number, nullptr ) ? number : 0;

		}

		save_facts look ( int32_t number ) const {

			save_facts out;

			if ( at->calls->save_ask )
				at->calls->save_ask ( at, save_act::LOOK, "", "", &number, &out );

			return out;

		}

		bool has ( const char* slot ) const {

			return ask ( save_act::FIND, slot, "" );

		}

		bool ask ( save_act act, const char* slot, const char* title ) const {

			int32_t number = 0;

			return at->calls->save_ask && at->calls->save_ask ( at, act, slot, title, &number, nullptr );

		}

	};

	struct web {

		context* at = nullptr;
		int32_t ask ( const web_request& request ) const {

			int32_t number = 0;

			return at->calls->web_ask && at->calls->web_ask ( at, web_act::ASK, &number, &request, nullptr ) ? number : 0;

		}

		int32_t get ( const char* address ) const {

			web_request made;

			made.address = address;

			return ask ( made );

		}

		web_answer look ( int32_t number ) const {

			web_answer out;

			if ( at->calls->web_ask )
				at->calls->web_ask ( at, web_act::LOOK, &number, nullptr, &out );

			return out;

		}

		bool say ( int32_t number, const char* words ) const {

			web_request made;

			made.body = words;
			made.size = words ? __builtin_strlen ( words ) : 0;
			made.words = true;

			return at->calls->web_ask && at->calls->web_ask ( at, web_act::SAY, &number, &made, nullptr );

		}

		bool send ( int32_t number, const void* bytes, int64_t size ) const {

			web_request made;

			made.body = bytes;
			made.size = size;

			return at->calls->web_ask && at->calls->web_ask ( at, web_act::SAY, &number, &made, nullptr );

		}

		bool hear ( int32_t number, web_answer& out ) const {

			return at->calls->web_ask && at->calls->web_ask ( at, web_act::HEAR, &number, nullptr, &out );

		}

		void end ( int32_t number ) const {

			if ( at->calls->web_ask )
				at->calls->web_ask ( at, web_act::END, &number, nullptr, nullptr );

		}

	};

	struct seats {

		context* at = nullptr;

		bool allowed ( int32_t slot, const char* right ) const {

			return ask ( seat_act::ALLOWED, slot, right );

		}

		void allow ( int32_t slot, const char* right, bool on = true ) const {

			ask ( on ? seat_act::ALLOW : seat_act::FORBID, slot, right );

		}

		void remove ( int32_t slot ) const {

			ask ( seat_act::REMOVE, slot, "" );

		}

		void voice ( int32_t slot, uint32_t talks, uint32_t hears ) const {

			seat_request made;

			made.act = seat_act::VOICE;
			made.slot = slot;
			made.talks = talks;
			made.hears = hears;

			if ( at->calls->seat_ask )
				at->calls->seat_ask ( at, &made );

		}

		bool ask ( seat_act act, int32_t slot, const char* right ) const {

			seat_request made;

			made.act = act;
			made.slot = slot;
			made.right = right;

			return !at->calls->seat_ask || at->calls->seat_ask ( at, &made );

		}

	};

	inline probe probe_flat ( const collider_2d& shape, vector2 from, float angle ) {

		probe made;

		made.flat = true;
		made.from = { from.x, from.y, 0.0f };
		made.turn = { 0.0f, 0.0f, sin ( angle * 0.5f ), cos ( angle * 0.5f ) };
		made.shape.shape = shape.shape;
		made.shape.size = { shape.size.x, shape.size.y, 1.0f };
		made.shape.radius = shape.radius;
		made.shape.height = shape.height;
		made.shape.center = { shape.center.x, shape.center.y, 0.0f };

		return made;

	}

	struct rays {

		context* at = nullptr;

		bool cast_2d ( vector2 from, vector2 direction, float distance, hit& out, uint32_t layers = 0xFFFFFFFFu, entity ignore = entity ( ) ) const {

			probe what;

			what.flat = true;
			what.from = { from.x, from.y, 0.0f };
			what.direction = { direction.x, direction.y, 0.0f };
			what.distance = distance;
			what.layers = layers;
			what.ignore = ignore;

			return find ( what, &out, 1 ) > 0;

		}

		bool cast_3d ( vector3 from, vector3 direction, float distance, hit& out, uint32_t layers = 0xFFFFFFFFu, entity ignore = entity ( ) ) const {

			return cast_3d_seen_by ( entity ( ), from, direction, distance, out, layers, ignore );

		}

		bool cast_3d_seen_by ( entity seer, vector3 from, vector3 direction, float distance, hit& out, uint32_t layers = 0xFFFFFFFFu, entity ignore = entity ( ), float moment = 0.0f ) const {

			probe what;

			what.from = from;
			what.direction = direction;
			what.distance = distance;
			what.layers = layers;
			what.ignore = ignore;
			what.seer = seer;
			what.moment = moment;

			return find ( what, &out, 1 ) > 0;

		}

		int32_t find ( const probe& what, hit* hits, int32_t most ) const {

			return at->calls->probe_find ? at->calls->probe_find ( at, &what, hits, nullptr, most ) : 0;

		}

		int32_t through ( const probe& what, passage* passages, int32_t most ) const {

			return at->calls->probe_find ? at->calls->probe_find ( at, &what, nullptr, passages, most ) : 0;

		}

		void many ( const probe* list, int32_t count, hit* hits ) const {

			if ( at->calls->probe_many )
				at->calls->probe_many ( at, list, count, hits );

		}

		bool sweep_3d ( const collider_3d& shape, vector3 from, quaternion turn, vector3 direction, float distance, hit& out, uint32_t layers = 0xFFFFFFFFu, entity ignore = entity ( ) ) const {

			probe what;

			what.kind = PROBE_SWEEP;
			what.shape = shape;
			what.from = from;
			what.turn = turn;
			what.direction = direction;
			what.distance = distance;
			what.layers = layers;
			what.ignore = ignore;

			return find ( what, &out, 1 ) > 0;

		}

		bool sweep_2d ( const collider_2d& shape, vector2 from, float angle, vector2 direction, float distance, hit& out, uint32_t layers = 0xFFFFFFFFu, entity ignore = entity ( ) ) const {

			probe what = probe_flat ( shape, from, angle );

			what.kind = PROBE_SWEEP;
			what.direction = { direction.x, direction.y, 0.0f };
			what.distance = distance;
			what.layers = layers;
			what.ignore = ignore;

			return find ( what, &out, 1 ) > 0;

		}

		int32_t touching_3d ( const collider_3d& shape, vector3 from, quaternion turn, hit* hits, int32_t most, uint32_t layers = 0xFFFFFFFFu, entity ignore = entity ( ) ) const {

			probe what;

			what.kind = PROBE_TOUCHING;
			what.shape = shape;
			what.from = from;
			what.turn = turn;
			what.layers = layers;
			what.ignore = ignore;

			return find ( what, hits, most );

		}

		int32_t touching_2d ( const collider_2d& shape, vector2 from, float angle, hit* hits, int32_t most, uint32_t layers = 0xFFFFFFFFu, entity ignore = entity ( ) ) const {

			probe what = probe_flat ( shape, from, angle );

			what.kind = PROBE_TOUCHING;
			what.layers = layers;
			what.ignore = ignore;

			return find ( what, hits, most );

		}

		bool nearest_3d ( vector3 from, float distance, hit& out, uint32_t layers = 0xFFFFFFFFu, entity ignore = entity ( ) ) const {

			probe what;

			what.kind = PROBE_NEAREST;
			what.from = from;
			what.distance = distance;
			what.layers = layers;
			what.ignore = ignore;

			return find ( what, &out, 1 ) > 0;

		}

		bool nearest_2d ( vector2 from, float distance, hit& out, uint32_t layers = 0xFFFFFFFFu, entity ignore = entity ( ) ) const {

			probe what;

			what.kind = PROBE_NEAREST;
			what.flat = true;
			what.from = { from.x, from.y, 0.0f };
			what.distance = distance;
			what.layers = layers;
			what.ignore = ignore;

			return find ( what, &out, 1 ) > 0;

		}

		int32_t through_3d ( vector3 from, vector3 direction, float distance, passage* passages, int32_t most, uint32_t layers = 0xFFFFFFFFu, entity ignore = entity ( ), entity seer = entity ( ), float moment = 0.0f ) const {

			probe what;

			what.kind = PROBE_THROUGH;
			what.from = from;
			what.direction = direction;
			what.distance = distance;
			what.layers = layers;
			what.ignore = ignore;
			what.seer = seer;
			what.moment = moment;

			return through ( what, passages, most );

		}

		int32_t through_2d ( vector2 from, vector2 direction, float distance, passage* passages, int32_t most, uint32_t layers = 0xFFFFFFFFu, entity ignore = entity ( ) ) const {

			probe what;

			what.kind = PROBE_THROUGH;
			what.flat = true;
			what.from = { from.x, from.y, 0.0f };
			what.direction = { direction.x, direction.y, 0.0f };
			what.distance = distance;
			what.layers = layers;
			what.ignore = ignore;

			return through ( what, passages, most );

		}

		bool cast_parts ( vector3 from, vector3 direction, float distance, part_hit& out, entity ignore = entity ( ) ) const {

			part_ray made;

			made.ignore = ignore;
			made.from = from;
			made.direction = direction;
			made.distance = distance;

			return at->calls->ray_cast_parts && at->calls->ray_cast_parts ( at, &made, &out );

		}

		bool cast_parts_seen_by ( entity seer, vector3 from, vector3 direction, float distance, part_hit& out, float moment = 0.0f ) const {

			part_ray made;

			made.seer = seer;
			made.ignore = seer;
			made.from = from;
			made.direction = direction;
			made.distance = distance;
			made.moment = moment;
			made.seen = true;

			return at->calls->ray_cast_parts && at->calls->ray_cast_parts ( at, &made, &out );

		}

	};

	struct random_stream {

		uint64_t state = 0;
		uint64_t increment = 1;

		uint32_t next ( ) {

			uint64_t old = state;

			state = old * 6364136223846793005ull + increment;

			uint32_t shifted = static_cast < uint32_t > ( ( ( old >> 18 ) ^ old ) >> 27 );
			uint32_t turn = static_cast < uint32_t > ( old >> 59 );

			return ( shifted >> turn ) | ( shifted << ( ( 32u - turn ) & 31u ) );

		}

		uint32_t below ( uint32_t bound ) {

			if ( bound <= 1 )
				return 0;

			uint64_t wide = static_cast < uint64_t > ( next ( ) ) * bound;
			uint32_t floor = ( 0u - bound ) % bound;

			while ( static_cast < uint32_t > ( wide ) < floor )
				wide = static_cast < uint64_t > ( next ( ) ) * bound;

			return static_cast < uint32_t > ( wide >> 32 );

		}

		int32_t range ( int32_t least, int32_t most ) {

			if ( most <= least )
				return least;

			uint32_t span = static_cast < uint32_t > ( static_cast < int64_t > ( most ) - least + 1 );

			return span == 0 ? static_cast < int32_t > ( next ( ) ) : static_cast < int32_t > ( static_cast < int64_t > ( least ) + below ( span ) );

		}

		float unit ( ) {

			return static_cast < float > ( next ( ) >> 8 ) * ( 1.0f / 16777216.0f );

		}

		float between ( float least, float most ) {

			return least + ( most - least ) * unit ( );

		}

		bool chance ( float odds ) {

			return unit ( ) < odds;

		}

		vector2 in_circle ( float radius ) {

			vector2 at;

			do {

				at.x = between ( -1.0f, 1.0f );
				at.y = between ( -1.0f, 1.0f );

			} while ( at.x * at.x + at.y * at.y > 1.0f );

			at.x *= radius;
			at.y *= radius;

			return at;

		}

	};

	struct random {

		context* at = nullptr;

		random_stream start ( entity one = entity ( ) ) const {

			random_stream made;

			if ( at->calls->random_start )
				at->calls->random_start ( at, &one, &made );

			return made;

		}

	};

	struct ui {

		context* at = nullptr;

		bool add ( const ui_item& item, ui_result* out = nullptr ) const {

			ui_result ignored;

			return at->calls->ui_add && at->calls->ui_add ( at, &item, out ? out : &ignored );

		}

		void open ( ui_kind kind, const char* key, int32_t index = 0, float width = 0.0f, float height = 0.0f ) const {

			ui_item made;

			made.kind = kind;
			made.key = key;
			made.index = index;
			made.width = width;
			made.height = height;
			add ( made );

		}

		void panel ( const char* key, int32_t index = 0 ) const {

			open ( ui_kind::PANEL, key, index );

		}

		void row ( const char* key, int32_t index = 0 ) const {

			open ( ui_kind::ROW, key, index );

		}

		void column ( const char* key, int32_t index = 0 ) const {

			open ( ui_kind::COLUMN, key, index );

		}

		void grid ( const char* key, float cell_width, float cell_height, int32_t index = 0 ) const {

			open ( ui_kind::GRID, key, index, cell_width, cell_height );

		}

		void scroller ( const char* key, int32_t index = 0 ) const {

			open ( ui_kind::SCROLLER, key, index );

		}

		void end ( ) const {

			open ( ui_kind::END, nullptr );

		}

		void space ( float weight = 1.0f, int32_t index = 0 ) const {

			ui_item made;

			made.kind = ui_kind::SPACE;
			made.key = "space";
			made.index = index;
			made.value = weight;
			add ( made );

		}

		void label ( const char* words, int32_t index = 0, const char* key = nullptr ) const {

			ui_item made;

			made.kind = ui_kind::LABEL;
			made.key = key;
			made.words = words;
			made.index = index;
			add ( made );

		}

		bool button ( const char* words, int32_t index = 0, const char* key = nullptr ) const {

			ui_item made;
			ui_result got;

			made.kind = ui_kind::BUTTON;
			made.key = key;
			made.words = words;
			made.index = index;

			return add ( made, &got ) && got.clicked;

		}

		bool check ( const char* words, bool& value, int32_t index = 0, const char* key = nullptr ) const {

			ui_item made;
			ui_result got;

			made.kind = ui_kind::CHECK;
			made.key = key;
			made.words = words;
			made.index = index;
			made.value = value ? 1.0f : 0.0f;

			if ( !add ( made, &got ) || !got.changed )
				return false;

			value = got.value != 0.0f;

			return true;

		}

		bool slider ( const char* key, float& value, float least, float most, int32_t index = 0 ) const {

			ui_item made;
			ui_result got;

			made.kind = ui_kind::SLIDER;
			made.key = key;
			made.index = index;
			made.value = value;
			made.least = least;
			made.most = most;

			if ( !add ( made, &got ) || !got.changed )
				return false;

			value = got.value;

			return true;

		}

		bool field ( const char* key, char* text, int32_t size, int32_t index = 0 ) const {

			ui_item made;
			ui_result got;

			made.kind = ui_kind::FIELD;
			made.key = key;
			made.index = index;
			made.edit = text;
			made.edit_size = size;

			return add ( made, &got ) && got.changed;

		}

		void picture ( const char* path, float width, float height, int32_t index = 0 ) const {

			ui_item made;

			made.kind = ui_kind::PICTURE;
			made.key = path;
			made.words = path;
			made.index = index;
			made.width = width;
			made.height = height;
			add ( made );

		}

		void progress ( const char* key, float amount, int32_t index = 0 ) const {

			ui_item made;

			made.kind = ui_kind::PROGRESS;
			made.key = key;
			made.index = index;
			made.value = amount;
			add ( made );

		}

		bool control ( const char* action, bool pad = false, int32_t index = 0 ) const {

			ui_item made;
			ui_result got;

			made.kind = ui_kind::CONTROL;
			made.key = action;
			made.index = index;
			made.value = pad ? 1.0f : 0.0f;

			return add ( made, &got ) && got.value != 0.0f;

		}

		void controls ( const char* key = "controls" ) const {

			open ( ui_kind::CONTROLS, key );

		}

		bool thumb_stick ( const char* action, float size = 0.0f, int32_t index = 0 ) const {

			ui_item made;
			ui_result got;

			made.kind = ui_kind::THUMB_STICK;
			made.key = action;
			made.index = index;
			made.width = size;

			return add ( made, &got ) && got.value != 0.0f;

		}

		bool thumb_button ( const char* action, const char* words, float size = 0.0f, int32_t index = 0 ) const {

			ui_item made;
			ui_result got;

			made.kind = ui_kind::THUMB_BUTTON;
			made.key = action;
			made.words = words;
			made.index = index;
			made.width = size;

			return add ( made, &got ) && got.value != 0.0f;

		}

		void controls_reset ( const char* action = nullptr ) const {

			stack ( ui_verb::RESET, action );

		}

		void set ( ui_property what, float a, float b = 0.0f, float c = 0.0f, float d = 0.0f ) const {

			const float values [ 4 ] = { a, b, c, d };

			if ( at->calls->ui_set )
				at->calls->ui_set ( at, what, values, 4 );

		}

		void anchor ( ui_anchor where, float dx = 0.0f, float dy = 0.0f ) const {

			int32_t place = static_cast < int32_t > ( where );

			if ( place >= 0 && place < 9 )
				set ( ui_property::ANCHOR, static_cast < float > ( place % 3 ) * 0.5f, static_cast < float > ( place / 3 ) * 0.5f, dx, dy );

		}

		void anchor_at ( float x, float y, float dx = 0.0f, float dy = 0.0f ) const {

			set ( ui_property::ANCHOR, x, y, dx, dy );

		}

		void stretch ( bool across = true, bool down = false ) const {

			set ( ui_property::STRETCH, across ? 1.0f : 0.0f, down ? 1.0f : 0.0f );

		}

		void bleed ( ) const {

			set ( ui_property::BLEED, 1.0f );

		}

		void enabled ( bool on ) const {

			set ( ui_property::ENABLED, on ? 1.0f : 0.0f );

		}

		bool style ( const char* name ) const {

			return at->calls->ui_style && at->calls->ui_style ( at, name );

		}

		bool screen ( const char* name, int32_t index = 0 ) const {

			ui_item made;

			made.kind = ui_kind::SCREEN;
			made.key = name;
			made.index = index;

			return add ( made );

		}

		int32_t stack ( ui_verb verb, const char* name = nullptr ) const {

			return at->calls->ui_stack ? at->calls->ui_stack ( at, verb, name ) : 0;

		}

		void push ( const char* name ) const {

			stack ( ui_verb::PUSH, name );

		}

		void pop ( ) const {

			stack ( ui_verb::POP );

		}

		bool top ( const char* name ) const {

			return stack ( ui_verb::TOP, name ) != 0;

		}

		bool back ( ) const {

			return stack ( ui_verb::BACK ) != 0;

		}

		int32_t depth ( ) const {

			return stack ( ui_verb::DEPTH );

		}

		const char* say_with ( const char* key, const ui_argument* given, int32_t given_count, bool counted, int64_t amount ) const {

			return at->calls->ui_say ? at->calls->ui_say ( at, key, given, given_count, counted, amount ) : key;

		}

		const char* say ( const char* key ) const {

			return say_with ( key, nullptr, 0, false, 0 );

		}

		const char* say ( const char* key, ui_argument a ) const {

			const ui_argument given [ 1 ] = { a };

			return say_with ( key, given, 1, false, 0 );

		}

		const char* say ( const char* key, ui_argument a, ui_argument b ) const {

			const ui_argument given [ 2 ] = { a, b };

			return say_with ( key, given, 2, false, 0 );

		}

		const char* say ( const char* key, ui_argument a, ui_argument b, ui_argument c ) const {

			const ui_argument given [ 3 ] = { a, b, c };

			return say_with ( key, given, 3, false, 0 );

		}

		const char* plural ( const char* key, int64_t amount ) const {

			const ui_argument given [ 1 ] = { ui_argument ( amount ) };

			return say_with ( key, given, 1, true, amount );

		}

		const char* plural ( const char* key, int64_t amount, ui_argument b ) const {

			const ui_argument given [ 2 ] = { ui_argument ( amount ), b };

			return say_with ( key, given, 2, true, amount );

		}

		const char* language ( const char* code = nullptr ) const {

			return at->calls->ui_language ? at->calls->ui_language ( at, code ) : "";

		}

		void columns ( const char* key, int32_t count, float cell_height = 0.0f, int32_t index = 0 ) const {

			ui_item made;

			made.kind = ui_kind::GRID;
			made.key = key;
			made.index = index;
			made.value = static_cast < float > ( count );
			made.height = cell_height;
			add ( made );

		}

		void size ( float width, float height ) const {

			set ( ui_property::SIZE, width, height );

		}

		void grow ( float weight = 1.0f ) const {

			set ( ui_property::GROW, weight );

		}

		void align ( ui_align how ) const {

			set ( ui_property::ALIGN, static_cast < float > ( static_cast < int32_t > ( how ) ) );

		}

		void gap ( float amount ) const {

			set ( ui_property::GAP, amount );

		}

		void padding ( float amount ) const {

			set ( ui_property::PADDING, amount );

		}

		bool press ( const char* action ) const {

			return at->calls->ui_press && at->calls->ui_press ( at, action );

		}

	};

	template < typename type >
	type& resource ( context& at, bool write ) {

		return *static_cast < type* > ( at.calls->resource ( &at, id_of < type > ( ), write ) );

	}

}

#include "rotations.h"

namespace std {

	template < typename type >
	struct tuple_size;

	template < size_t index, typename type >
	struct tuple_element;

	template < typename... parts >
	struct tuple_size < lathe::row < parts... > > {

		enum : size_t { value = sizeof... ( parts ) };

	};

	template < size_t index, typename... parts >
	struct tuple_element < index, lathe::row < parts... > > {

		typedef typename lathe::pick < index, parts... >::kind type;

	};

}