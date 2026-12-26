#pragma once

#include "basics.h"
#include "placement.h"
#include "graphics.h"

namespace lathe {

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
		bool shown = false;
		bool shadows = true;
		bool spare [ 2 ] = { };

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
		bool round = false;
		bool spare [ 2 ] = { };

	};

	struct ribbon_2d {

		text edge;
		text fill;
		vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };
		float width = 0.5f;
		float length = 1.0f;
		float outside = 0.5f;
		float tile = 1.0f;
		bool fits = false;
		bool smooth = false;
		bool spare [ 6 ] = { };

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
		JOINT_2D_WHEEL = 6,
		JOINT_2D_PULL = 7,
		JOINT_2D_RUB = 8,
		JOINT_2D_FOLLOW = 9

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
		entity along;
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
		text steps;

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
		text steps;

	};

	struct hair_3d {

		text joint;
		text model;
		text picture;
		text material;
		vector4 color = { 0.2f, 0.11f, 0.06f, 1.0f };
		float rough = 0.5f;
		vector3 size = { 1.0f, 1.0f, 1.0f };
		float cover = 0.55f;
		int32_t strands = 200;
		int32_t locks = 2000;
		int32_t points = 10;
		int32_t seed = 1;
		float length = 0.3f;
		float uneven = 0.2f;
		float lie = 0.8f;
		vector3 comb = { 0.0f, -1.0f, -0.4f };
		float width = 0.004f;
		float weight = 1.0f;
		float bend = 0.2f;
		float hold = 0.02f;
		float damping = 0.5f;
		float air = 1.2f;
		float thickness = 0.004f;
		float friction = 0.3f;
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
		ZONE_WATER = 2,
		ZONE_CLIMB = 3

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
		float angle = 0.0f;
		float turn_most = 10.0f;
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
		text cuts;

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

	struct voxels_3d {

		text kinds;
		buffer < uint8_t > start;
		buffer < uint8_t > cells;
		vector3 size = { 4.0f, 3.0f, 0.5f };
		float cell = 0.1f;
		uint32_t kind = 1;
		uint32_t hold = BREAK_BOTTOM;
		int32_t keep = 8;
		int32_t most = 64;
		int64_t since = 0;
		entity from;

	};

	enum carve_form : uint32_t {

		CARVE_BALL = 0,
		CARVE_BOX = 1,
		CARVE_CAPSULE = 2

	};

	struct carve_3d {

		entity into;
		vector3 at;
		vector3 to;
		vector4 turn = { 0.0f, 0.0f, 0.0f, 1.0f };
		vector3 half = { 0.5f, 0.5f, 0.5f };
		float radius = 0.5f;
		uint32_t shape = CARVE_BALL;
		float power = 0.0f;

	};

	struct fill_3d {

		entity into;
		vector3 at;
		vector3 to;
		vector4 turn = { 0.0f, 0.0f, 0.0f, 1.0f };
		vector3 half = { 0.5f, 0.5f, 0.5f };
		float radius = 0.5f;
		uint32_t shape = CARVE_BALL;
		uint32_t kind = 1;

	};

	struct carved_3d {

		entity from;
		vector3 middle;
		int32_t cells = 0;
		int32_t loose = 0;
		float weight = 0.0f;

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
		WALKER_SWIM_ENDED = 5,
		WALKER_CLIMB_BEGAN = 6,
		WALKER_CLIMB_ENDED = 7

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
		float climb_speed = 2.5f;
		float climb_acceleration = 25.0f;
		float climb_jump_speed = 3.0f;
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
		bool climbing = false;
		bool spare [ 3 ] = { };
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

	struct scene_physics {

		vector3 gravity = { 0.0f, -9.81f, 0.0f };
		vector2 gravity_2d = { 0.0f, -9.81f };
		int32_t substeps = 0;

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
		PROBE_THROUGH,
		PROBE_WATER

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

}