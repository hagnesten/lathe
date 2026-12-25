#pragma once

#include "basics.h"

namespace lathe {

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

		bool held ( uint32_t action ) const {

			return ( buttons & action ) != 0;

		}

	};

	struct local_inputs {

		uint32_t present = 0;
		uint32_t spare = 0;
		input players [ LATHE_LOCAL_PLAYERS ];

		bool joined ( int32_t player ) const {

			return player >= 0 && player < LATHE_LOCAL_PLAYERS && ( present >> player & 1u ) != 0;

		}

	};

	enum cursor_mode : uint32_t {

		CURSOR_AUTO = 0,
		CURSOR_SHOWN = 1,
		CURSOR_HELD = 2

	};

	struct cursor {

		uint32_t mode = CURSOR_AUTO;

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

	enum class pattern_stand : uint8_t {

		AS_SAVED,
		AT,
		AT_TURNED,
		FLAT

	};

	enum class scene_act : uint8_t {

		LOOK,
		ADD,
		DROP

	};

	enum class scene_state : uint8_t {

		SHUT,
		COMING,
		OPEN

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

}