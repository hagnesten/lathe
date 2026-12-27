#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"

#define TYPES_NONE -1
#define TYPES_ASSET_NONE 0
#define TYPES_ASSET_PICTURE 1
#define TYPES_ASSET_MODEL 2
#define TYPES_ASSET_SOUND 3
#define TYPES_ASSET_FONT 4
#define TYPES_ASSET_MAP 5
#define TYPES_ASSET_GRADE 6
#define TYPES_ASSET_MACHINE 7
#define TYPES_ASSET_RAGDOLL 8
#define TYPES_ASSET_RIG 9
#define TYPES_ASSET_ROVE 10
#define TYPES_ASSET_STANCES 11
#define TYPES_ASSET_MATERIAL 12
#define TYPES_ASSET_PROFILE 13
#define TYPES_ASSET_TAKE 14
#define TYPES_ASSET_TABLE 15
#define TYPES_ASSET_DATA 16
#define TYPES_ASSET_TILES 17
#define TYPES_ASSET_GRAINS 18
#define TYPES_ASSET_CELS 19
#define TYPES_ASSET_FILM 20
#define TYPES_ASSET_CELLS 21
#define TYPES_ASSET_SPLATS 22
#define TYPES_ASSET_HEIGHTS 23
#define TYPES_ASSET_CODE 24
#define TYPES_ASSET_KINDS 25
#define TYPES_ASSET_SHADE 25
#define TYPES_ASSET_SHINE 26
#define TYPES_ASSET_BAKED 27
#define TYPES_ASSET_SCENE 28
#define TYPES_ASSET_GROUND 29
#define TYPES_ASSET_MIND 30
#define TYPES_ASSET_DEEDS 31
#define TYPES_ASSET_PAGE 32
#define TYPES_ASSET_LAST 32
#define TYPES_ALIGN_MOST 64
#define TYPES_SIZE_MOST 8192
#define TYPES_VERSION_MOST 1000000000
#define TYPES_LIGHT_SUN 0u
#define TYPES_LIGHT_POINT 1u
#define TYPES_LIGHT_SPOT 2u
#define TYPES_LIGHT_AREA 3u
#define TYPES_RIGID_BODY_3D_SIZE 52
#define TYPES_COLLIDER_3D_SIZE 80
#define TYPES_RIGID_BODY_2D_SIZE 40
#define TYPES_COLLIDER_2D_SIZE 56
#define TYPES_COLLISION_3D_SIZE 56
#define TYPES_COLLISION_2D_SIZE 48
#define TYPES_PHYSICS_SETTINGS_SIZE 160
#define TYPES_PHYSICS_LAYERS 32
#define TYPES_BODY_DYNAMIC 0u
#define TYPES_BODY_KINEMATIC 1u
#define TYPES_BODY_STATIC 2u
#define TYPES_COLLIDER_BOX 0u
#define TYPES_COLLIDER_SPHERE 1u
#define TYPES_COLLIDER_CAPSULE 2u
#define TYPES_COLLIDER_CYLINDER 3u
#define TYPES_COLLIDER_CONE 4u
#define TYPES_SOUND_3D_BUS 32
#define TYPES_SOUND_3D_LEVELS 44
#define TYPES_PARTICLES_OVER_LIFE 80
#define TYPES_GRADIENT_KEYS 8
#define TYPES_GRADIENT_SIZE 164
#define TYPES_GRADIENT_COLORS 36
#define TYPES_CURVE_KEYS 8
#define TYPES_CURVE_SIZE 68
#define TYPES_PARTICLES_ALPHA 0u
#define TYPES_PARTICLES_ADD 1u
#define TYPES_PARTICLES_MOST 4096
#define TYPES_SPRITE_SHEET_MOST 256u
#define TYPES_TILE_MAP_2D_SIZE 88
#define TYPES_LAY_2D_SIZE 32
#define TYPES_LIGHT_2D_POINT 0u
#define TYPES_LIGHT_2D_GLOBAL 1u
#define TYPES_TILE_MAP_SIDE_MOST 4096u
#define TYPES_SPRITE_FLAT 0u
#define TYPES_SPRITE_CAMERA 1u
#define TYPES_SPRITE_UPRIGHT 2u
#define TYPES_NAV_FROM_CHILDREN 1u
#define TYPES_NAV_FROM_STILL 2u
#define TYPES_IK_TWO_BONE 0u
#define TYPES_IK_CCD 1u
#define TYPES_ANIMATION_EVENT_2D_SIZE 24
#define TYPES_SKELETON_3D_SIZE 40
#define TYPES_SKELETON_3D_JOINTS 16
#define TYPES_SKELETON_3D_MOVED 24
#define TYPES_ANIMATOR_3D_STATE 176
#define TYPES_ANIMATION_EVENT_3D_SIZE 24
#define TYPES_IK_3D_ORDER 104
#define TYPES_LEGS_3D_STATE 64
#define TYPES_TIE_3D_ORDER 4
#define TYPES_SWAY_3D_ORDER 32
#define TYPES_SWAY_3D_STATE 40
#define TYPES_HIT_3D_SIZE 32
#define TYPES_NET_ENTITY_SIZE 16
#define TYPES_NET_INPUT_SIZE 972
#define TYPES_NETWORK_SIZE 80
#define TYPES_NET_PEER_SIZE 8
#define TYPES_NET_AWAY_SIZE 8
#define TYPES_NET_ODD_SIZE 20
#define TYPES_GUESS_ANSWER_SIZE 8
#define TYPES_NET_SIGHT_SIZE 12
#define TYPES_NET_LENT_SIZE 8
#define TYPES_NET_WALL_SIZE 24
#define TYPES_REPLICATE_FOLLOW 0u
#define TYPES_REPLICATE_ON 1u
#define TYPES_REPLICATE_OFF 2u
#define TYPES_FLOW_NONE 0u
#define TYPES_FLOW_TO_SERVER 1u
#define TYPES_FLOW_TO_CLIENTS 2u
#define TYPES_FLATTEN_3D_SIZE 80
#define TYPES_HANDOVER_2D_SIZE 40
#define TYPES_FLAT_3D_SIZE 24
#define TYPES_DEPTH_3D_SIZE 24
#define TYPES_NET_OFFLINE 0u
#define TYPES_NET_SERVER 1u
#define TYPES_NET_CLIENT 2u

namespace lathe {

	struct older;

}

namespace world {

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

	enum class field_layers : uint8_t {

		NONE,
		ONE,
		MANY

	};

	struct field_record {

		stock::text name;
		field_kind kind = field_kind::INT32;
		int32_t offset = 0;
		int32_t count = 1;
		int32_t record = TYPES_NONE;
		field_kind item = field_kind::BUFFER;
		int32_t item_record = TYPES_NONE;
		bool keyed = false;
		stock::text was;
		stock::list < stock::text > names;
		bool color = false;
		int32_t asset = TYPES_ASSET_NONE;
		field_layers layers = field_layers::NONE;
		uint8_t replicate = TYPES_REPLICATE_FOLLOW;
		float step = 0.0f;
		double least = 0.0;
		double most = 0.0;
		stock::text words;
		stock::text unit;
		stock::text tip;
		stock::text object;
		bool hidden = false;
		bool unsaved = false;
		bool translated = false;
		bool typed = false;
		uint32_t shown_for = 0;
		int32_t boxes = 0;

	};

	struct type_range {

		int32_t from = 0;
		int32_t size = 0;

	};

	struct type_record {

		stock::text name;
		int32_t size = 0;
		int32_t align = 1;
		type_role role = type_role::COMPONENT;
		type_clock clock = type_clock::TICK;
		bool interpolated = false;
		stock::list < field_record > fields;
		stock::list < type_range > ranges;
		stock::list < uint8_t > defaults;
		uint64_t layout_hash = 0;
		bool holds_handles = false;
		bool replicated = false;
		uint8_t flow = TYPES_FLOW_NONE;
		bool unreliable = false;
		bool guessed = false;
		stock::text needs;
		stock::text roster;
		stock::text was;
		int32_t version = 1;
		void ( *upgrade ) ( const lathe::older& from, void* now ) = nullptr;
		bool told = false;
		bool waits = false;
		bool typed = false;
		stock::text typed_tip;
		stock::list < int32_t > gained;
		stock::list < int32_t > lost;

	};

	struct type_registry {

		stock::list < type_record > types;
		stock::table < stock::text, int32_t > names;
		int32_t builtin = 0;
		int32_t vector2 = TYPES_NONE;
		int32_t vector3 = TYPES_NONE;
		int32_t vector4 = TYPES_NONE;
		int32_t quaternion = TYPES_NONE;
		int32_t vector2d = TYPES_NONE;
		int32_t vector3d = TYPES_NONE;
		int32_t gradient = TYPES_NONE;
		int32_t input_event = TYPES_NONE;
		int32_t input_mark = TYPES_NONE;
		int32_t parent = TYPES_NONE;
		int32_t children = TYPES_NONE;
		int32_t position = TYPES_NONE;
		int32_t rotation = TYPES_NONE;
		int32_t scale = TYPES_NONE;
		int32_t position_2d = TYPES_NONE;
		int32_t rotation_2d = TYPES_NONE;
		int32_t scale_2d = TYPES_NONE;
		int32_t world_transform = TYPES_NONE;
		int32_t tick = TYPES_NONE;
		int32_t input = TYPES_NONE;
		int32_t local_inputs = TYPES_NONE;
		int32_t scene_entry = TYPES_NONE;
		int32_t pattern_member = TYPES_NONE;
		int32_t view = TYPES_NONE;
		int32_t shape_2d = TYPES_NONE;
		int32_t camera_2d = TYPES_NONE;
		int32_t name = TYPES_NONE;
		int32_t mesh_3d = TYPES_NONE;
		int32_t camera_3d = TYPES_NONE;
		int32_t light_3d = TYPES_NONE;
		int32_t model_3d = TYPES_NONE;
		int32_t animation_3d = TYPES_NONE;
		int32_t post_3d = TYPES_NONE;
		int32_t exposure_3d = TYPES_NONE;
		int32_t photo_3d = TYPES_NONE;
		int32_t grading_3d = TYPES_NONE;
		int32_t hues_3d = TYPES_NONE;
		int32_t lens_3d = TYPES_NONE;
		int32_t crease_3d = TYPES_NONE;
		int32_t focus_3d = TYPES_NONE;
		int32_t motion_3d = TYPES_NONE;
		int32_t detail_3d = TYPES_NONE;
		int32_t resolution_3d = TYPES_NONE;
		int32_t quality_3d = TYPES_NONE;
		int32_t quality_for = TYPES_NONE;
		int32_t zone_3d = TYPES_NONE;
		int32_t mirror_3d = TYPES_NONE;
		int32_t spill_3d = TYPES_NONE;
		int32_t material_3d = TYPES_NONE;
		int32_t shared_value = TYPES_NONE;
		int32_t liquid_3d = TYPES_NONE;
		int32_t wind_3d = TYPES_NONE;
		int32_t fog_3d = TYPES_NONE;
		int32_t light_layers = TYPES_NONE;
		int32_t cloud_3d = TYPES_NONE;
		int32_t water_3d = TYPES_NONE;
		int32_t beam_3d = TYPES_NONE;
		int32_t mist_3d = TYPES_NONE;
		int32_t surround_3d = TYPES_NONE;
		int32_t light_grid_3d = TYPES_NONE;
		int32_t flat_mirror_3d = TYPES_NONE;
		int32_t decal_3d = TYPES_NONE;
		int32_t splats_3d = TYPES_NONE;
		int32_t lit_3d = TYPES_NONE;
		int32_t order_3d = TYPES_NONE;
		int32_t mark_3d = TYPES_NONE;
		int32_t materials_3d = TYPES_NONE;
		int32_t values_3d = TYPES_NONE;
		int32_t filter_3d = TYPES_NONE;
		int32_t pass_3d = TYPES_NONE;
		int32_t camera_picture = TYPES_NONE;
		int32_t live_picture = TYPES_NONE;
		int32_t live_buffer = TYPES_NONE;
		int32_t flare_3d = TYPES_NONE;
		int32_t finish_3d = TYPES_NONE;
		int32_t bake_3d = TYPES_NONE;
		int32_t baked_3d = TYPES_NONE;
		int32_t sky_3d = TYPES_NONE;
		int32_t atmosphere_3d = TYPES_NONE;
		int32_t day_3d = TYPES_NONE;
		int32_t trail_3d = TYPES_NONE;
		int32_t shaped_3d = TYPES_NONE;
		int32_t line_3d = TYPES_NONE;
		int32_t sprite_3d = TYPES_NONE;
		int32_t sound_3d = TYPES_NONE;
		int32_t listener_3d = TYPES_NONE;
		int32_t surface_3d = TYPES_NONE;
		int32_t air_3d = TYPES_NONE;
		int32_t ambience_3d = TYPES_NONE;
		int32_t ambience_layer_3d = TYPES_NONE;
		int32_t echoes_3d = TYPES_NONE;
		int32_t echo_point_3d = TYPES_NONE;
		int32_t film = TYPES_NONE;
		int32_t curve = TYPES_NONE;
		int32_t rigid_body_3d = TYPES_NONE;
		int32_t collider_3d = TYPES_NONE;
		int32_t rigid_body_2d = TYPES_NONE;
		int32_t collider_2d = TYPES_NONE;
		int32_t collision_3d = TYPES_NONE;
		int32_t collision_2d = TYPES_NONE;
		int32_t physics_settings = TYPES_NONE;
		int32_t scene_physics = TYPES_NONE;
		int32_t physics_state = TYPES_NONE;
		int32_t joint_3d = TYPES_NONE;
		int32_t joint_2d = TYPES_NONE;
		int32_t joint_axes_3d = TYPES_NONE;
		int32_t joint_pose_3d = TYPES_NONE;
		int32_t servo = TYPES_NONE;
		int32_t servo_reach = TYPES_NONE;
		int32_t joint_break = TYPES_NONE;
		int32_t breakable_3d = TYPES_NONE;
		int32_t broken_3d = TYPES_NONE;
		int32_t break_3d = TYPES_NONE;
		int32_t voxels_3d = TYPES_NONE;
		int32_t carve_3d = TYPES_NONE;
		int32_t fill_3d = TYPES_NONE;
		int32_t carved_3d = TYPES_NONE;
		int32_t take_3d = TYPES_NONE;
		int32_t taken_3d = TYPES_NONE;
		int32_t take_event = TYPES_NONE;
		int32_t rope_3d = TYPES_NONE;
		int32_t rope_2d = TYPES_NONE;
		int32_t outline_2d = TYPES_NONE;
		int32_t heights_3d = TYPES_NONE;
		int32_t ribbon_2d = TYPES_NONE;
		int32_t conveyor_3d = TYPES_NONE;
		int32_t conveyor_2d = TYPES_NONE;
		int32_t one_way_3d = TYPES_NONE;
		int32_t one_way_2d = TYPES_NONE;
		int32_t vehicle = TYPES_NONE;
		int32_t vehicle_wheel = TYPES_NONE;
		int32_t cloth_3d = TYPES_NONE;
		int32_t soft_body_3d = TYPES_NONE;
		int32_t hair_3d = TYPES_NONE;
		int32_t soft_pin_3d = TYPES_NONE;
		int32_t drops_3d = TYPES_NONE;
		int32_t liquid_spout_3d = TYPES_NONE;
		int32_t liquid_meter_3d = TYPES_NONE;
		int32_t enclosure = TYPES_NONE;
		int32_t enclosure_event = TYPES_NONE;
		int32_t force_zone_3d = TYPES_NONE;
		int32_t force_zone_2d = TYPES_NONE;
		int32_t walker_order = TYPES_NONE;
		int32_t walker = TYPES_NONE;
		int32_t walker_event = TYPES_NONE;
		int32_t thrown = TYPES_NONE;
		int32_t thrown_event = TYPES_NONE;
		int32_t particles_3d = TYPES_NONE;
		int32_t sprite_2d = TYPES_NONE;
		int32_t flipbook = TYPES_NONE;
		int32_t cels_2d = TYPES_NONE;
		int32_t cels_event_2d = TYPES_NONE;
		int32_t peg_2d = TYPES_NONE;
		int32_t tile_map_2d = TYPES_NONE;
		int32_t lay_2d = TYPES_NONE;
		int32_t tile_object_2d = TYPES_NONE;
		int32_t light_2d = TYPES_NONE;
		int32_t object_2d = TYPES_NONE;
		int32_t nav_mesh_3d = TYPES_NONE;
		int32_t nav_agent_3d = TYPES_NONE;
		int32_t mind = TYPES_NONE;
		int32_t deeds = TYPES_NONE;
		int32_t interface_page = TYPES_NONE;
		int32_t interface_panel = TYPES_NONE;
		int32_t deed_sent = TYPES_NONE;
		int32_t nav_agent_2d = TYPES_NONE;
		int32_t nav_flyer_3d = TYPES_NONE;
		int32_t nav_spot = TYPES_NONE;
		int32_t senses = TYPES_NONE;
		int32_t noticed = TYPES_NONE;
		int32_t noise_made = TYPES_NONE;
		int32_t sensed = TYPES_NONE;
		int32_t camera_rig = TYPES_NONE;
		int32_t hands_3d = TYPES_NONE;
		int32_t bag_slot = TYPES_NONE;
		int32_t bag = TYPES_NONE;
		int32_t pickup = TYPES_NONE;
		int32_t stat = TYPES_NONE;
		int32_t stats = TYPES_NONE;
		int32_t effect = TYPES_NONE;
		int32_t effects = TYPES_NONE;
		int32_t ability = TYPES_NONE;
		int32_t abilities = TYPES_NONE;
		int32_t facts = TYPES_NONE;
		int32_t quest = TYPES_NONE;
		int32_t quests = TYPES_NONE;
		int32_t talk = TYPES_NONE;
		int32_t nav_area_3d = TYPES_NONE;
		int32_t nav_costs_3d = TYPES_NONE;
		int32_t nav_leap = TYPES_NONE;
		int32_t attack_rule = TYPES_NONE;
		int32_t nav_leaps_3d = TYPES_NONE;
		int32_t nav_link_3d = TYPES_NONE;
		int32_t bone_2d = TYPES_NONE;
		int32_t skin_2d = TYPES_NONE;
		int32_t ik_2d = TYPES_NONE;
		int32_t clip_2d = TYPES_NONE;
		int32_t animator_2d = TYPES_NONE;
		int32_t animation_event_2d = TYPES_NONE;
		int32_t net_entity = TYPES_NONE;
		int32_t net_input = TYPES_NONE;
		int32_t input_past = TYPES_NONE;
		int32_t network = TYPES_NONE;
		int32_t net_peer = TYPES_NONE;
		int32_t net_away = TYPES_NONE;
		int32_t net_odd = TYPES_NONE;
		int32_t guess_answer = TYPES_NONE;
		int32_t net_sight = TYPES_NONE;
		int32_t net_wall = TYPES_NONE;
		int32_t net_ahead = TYPES_NONE;
		int32_t net_soft = TYPES_NONE;
		int32_t net_lent = TYPES_NONE;
		int32_t net_part = TYPES_NONE;
		int32_t open_scene = TYPES_NONE;
		int32_t skeleton_3d = TYPES_NONE;
		int32_t animator_3d = TYPES_NONE;
		int32_t gesture_3d = TYPES_NONE;
		int32_t arrive_3d = TYPES_NONE;
		int32_t stepped_3d = TYPES_NONE;
		int32_t morph_3d = TYPES_NONE;
		int32_t animation_event_3d = TYPES_NONE;
		int32_t ik_3d = TYPES_NONE;
		int32_t feet_3d = TYPES_NONE;
		int32_t legs_3d = TYPES_NONE;
		int32_t pace_3d = TYPES_NONE;
		int32_t pace_budget = TYPES_NONE;
		int32_t last_crash = TYPES_NONE;
		int32_t rig_3d = TYPES_NONE;
		int32_t stances_3d = TYPES_NONE;
		int32_t wear_3d = TYPES_NONE;
		int32_t rove_3d = TYPES_NONE;
		int32_t tie_3d = TYPES_NONE;
		int32_t sway_3d = TYPES_NONE;
		int32_t ragdoll_3d = TYPES_NONE;
		int32_t hit_3d = TYPES_NONE;
		int32_t flatten_3d = TYPES_NONE;
		int32_t plane_3d = TYPES_NONE;
		int32_t handover_2d = TYPES_NONE;
		int32_t flat_3d = TYPES_NONE;
		int32_t depth_3d = TYPES_NONE;
		int32_t pixel_3d = TYPES_NONE;
		int32_t flow = TYPES_NONE;
		int32_t random_settings = TYPES_NONE;
		int32_t follow = TYPES_NONE;
		int32_t view_layer = TYPES_NONE;
		int32_t camera_layers = TYPES_NONE;
		int32_t switched_off = TYPES_NONE;
		int32_t resting = TYPES_NONE;
		int32_t stays = TYPES_NONE;
		int32_t path_3d = TYPES_NONE;
		int32_t scatter_3d = TYPES_NONE;
		int32_t snap_3d = TYPES_NONE;
		int32_t blockout_3d = TYPES_NONE;
		int32_t text_3d = TYPES_NONE;
		int32_t overhead_3d = TYPES_NONE;
		int32_t rows_3d = TYPES_NONE;
		int32_t earth_place = TYPES_NONE;
		int32_t built_gone = TYPES_NONE;
		int32_t unseen = TYPES_NONE;
		int32_t cutscene = TYPES_NONE;
		int32_t cut_part = TYPES_NONE;
		int32_t push_3d = TYPES_NONE;
		int32_t block_3d = TYPES_NONE;
		int32_t still = TYPES_NONE;
		int32_t scene_region = TYPES_NONE;
		int32_t scene_visitor = TYPES_NONE;
		int32_t built = TYPES_NONE;
		int32_t nested_scene = TYPES_NONE;
		int32_t scene_note = TYPES_NONE;
		int32_t cursor = TYPES_NONE;
		int32_t follow_2d = TYPES_NONE;
		int32_t room_2d = TYPES_NONE;
		int32_t gather_2d = TYPES_NONE;
		int32_t gathered_2d = TYPES_NONE;
		int32_t parallax_2d = TYPES_NONE;
		int32_t shot = TYPES_NONE;
		int32_t parting = TYPES_NONE;
		int32_t shake = TYPES_NONE;
		int32_t kick = TYPES_NONE;
		int32_t jolt = TYPES_NONE;
		int32_t glow_2d = TYPES_NONE;
		int32_t flood_2d = TYPES_NONE;
		int32_t grains_2d = TYPES_NONE;
		int32_t pour_2d = TYPES_NONE;
		int32_t order_2d = TYPES_NONE;
		int32_t stretch_2d = TYPES_NONE;
		int32_t stencil_2d = TYPES_NONE;
		int32_t cut_2d = TYPES_NONE;
		int32_t material_2d = TYPES_NONE;
		int32_t morph_2d = TYPES_NONE;
		int32_t shadow_2d = TYPES_NONE;
		int32_t beside = TYPES_NONE;
		int32_t scene_made = TYPES_NONE;

	};

	struct type_row;

	int32_t field_size ( field_kind kind );

	int32_t field_align ( const type_registry& registry, const field_record& field );

	int32_t field_bytes ( const type_registry& registry, const field_record& field );

	const char* field_kind_name ( field_kind kind );

	const char* type_role_name ( type_role role );

	bool types_add ( type_registry& registry, type_record record, int32_t& id, stock::text& why );

	bool types_check ( const type_registry& registry, const type_record& record, stock::text& why );

	void types_ranges ( const type_registry& registry, type_record& record );

	void types_add_range ( stock::list < type_range >& ranges, int32_t from, int32_t size );

	uint64_t types_layout_hash ( const type_registry& registry, const type_record& record );

	int32_t types_find ( const type_registry& registry, const char* name );

	int32_t types_known ( const type_registry& registry, const char* name );

	const field_record* types_field ( const type_record& record, const char* name );

	const type_record* types_at ( const type_registry& registry, int32_t id );

	const field_record* types_field ( const type_registry& registry, int32_t type, const stock::text& name, field_record& part );

	const field_record* types_listed ( const type_registry& registry, int32_t type, const stock::text& name, int32_t& slot );

	const field_record* types_listed ( const type_registry& registry, int32_t type, const stock::text& name, int32_t& slot, field_record& item );

	field_record types_part ( const type_registry& registry, const field_record& field, int32_t at );

	void types_builtin ( type_registry& registry );

	void types_add_row ( type_registry& registry, const type_row& row );

	void types_put_float ( stock::list < uint8_t >& bytes, int32_t offset, float value );

	bool field_lists ( const field_record& field );
	field_record field_items ( const type_registry& registry, const field_record& field, int32_t bytes );

	int32_t field_item_size ( const type_registry& registry, const field_record& field );

	field_record field_make ( const char* name, field_kind kind, int32_t offset, int32_t count = 1, int32_t record = TYPES_NONE );

	bool field_names_color ( const char* name );

	int32_t field_names_asset ( const char* name );

}