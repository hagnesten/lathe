#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"

#define PAD_TOUCH_COUNT 2
#define PAD_EXTRA_COUNT 32
#define PAD_HAT_CENTER -1
#define PAD_FEATURE_RUMBLE 0x001u
#define PAD_FEATURE_MOTION 0x002u
#define PAD_FEATURE_TOUCHPAD 0x004u
#define PAD_FEATURE_LIGHT 0x008u
#define PAD_FEATURE_PLAYER_LIGHTS 0x010u
#define PAD_FEATURE_TRIGGER_EFFECTS 0x020u
#define PAD_FEATURE_PADDLES 0x040u
#define PAD_FEATURE_BATTERY 0x080u
#define PAD_FEATURE_FORCE 0x100u
#define PAD_FEATURE_MUTE_LIGHT 0x200u
#define PAD_PULLS 3
#define PAD_GRAVITY 9.80665f
#define PAD_RADIANS_PER_DEGREE 0.017453292519943295f

namespace os {

	enum class pad_button : int32_t {

		SOUTH,
		EAST,
		WEST,
		NORTH,
		LEFT_SHOULDER,
		RIGHT_SHOULDER,
		LEFT_TRIGGER,
		RIGHT_TRIGGER,
		SELECT,
		START,
		HOME,
		LEFT_STICK,
		RIGHT_STICK,
		DPAD_UP,
		DPAD_DOWN,
		DPAD_LEFT,
		DPAD_RIGHT,
		TOUCHPAD,
		SHARE,
		MUTE,
		PADDLE_1,
		PADDLE_2,
		PADDLE_3,
		PADDLE_4,
		EXTRA,
		COUNT = EXTRA + PAD_EXTRA_COUNT,
		NONE = -1

	};

	enum class pad_axis : int32_t {

		LEFT_X,
		LEFT_Y,
		RIGHT_X,
		RIGHT_Y,
		LEFT_TRIGGER,
		RIGHT_TRIGGER,
		STEER,
		THROTTLE,
		BRAKE,
		CLUTCH,
		TWIST,
		SLIDER,
		COUNT,
		NONE = -1

	};

	enum class pad_kind : int32_t {

		GAMEPAD,
		WHEEL,
		FLIGHT_STICK,
		ARCADE_STICK,
		DANCE_PAD,
		GUITAR,
		DRUMS,
		OTHER

	};

	enum class pad_family : int32_t {

		GENERIC,
		XINPUT,
		DUALSHOCK,
		DUALSENSE,
		SWITCH_PRO,
		JOYCON_LEFT,
		JOYCON_RIGHT

	};

	enum class pad_link : int32_t {

		UNKNOWN,
		WIRED,
		WIRELESS

	};

	struct pad_touch {

		bool down = false;
		int32_t id = 0;
		float x = 0.0f;
		float y = 0.0f;

	};

	struct pad_state {

		uint64_t buttons = 0;
		float axes [ static_cast < int32_t > ( pad_axis::COUNT ) ] = { };
		pad_touch touches [ PAD_TOUCH_COUNT ];
		float gyro [ 3 ] = { };
		float acceleration [ 3 ] = { };
		float battery = -1.0f;
		bool charging = false;

	};

	enum class trigger_feel : uint8_t {

		LOOSE,
		STIFF,
		SNAP,
		BUZZ

	};

	struct pad_trigger {

		trigger_feel feel = trigger_feel::LOOSE;
		float from = 0.0f;
		float to = 1.0f;
		float strength = 0.0f;
		float rate = 0.0f;

		bool operator== ( const pad_trigger& other ) const = default;

	};

	enum class pad_pull : int32_t {

		PUSH,
		CENTER,
		DRAG

	};

	struct pad_dress {

		bool lit = false;
		float light [ 3 ] = { };
		float pulls [ PAD_PULLS ] = { };
		pad_trigger left;
		pad_trigger right;

		bool operator== ( const pad_dress& other ) const = default;

	};

	struct pad_info {

		uint32_t id = 0;
		stock::text key;
		stock::text name;
		uint16_t vendor = 0;
		uint16_t product = 0;
		pad_kind kind = pad_kind::GAMEPAD;
		pad_family family = pad_family::GENERIC;
		pad_link link = pad_link::UNKNOWN;
		uint32_t features = 0;

	};

	inline uint64_t pad_bit ( pad_button which ) {

		int32_t at = static_cast < int32_t > ( which );

		return at >= 0 && at < static_cast < int32_t > ( pad_button::COUNT ) ? 1ull << at : 0;

	}

	inline bool pad_held ( const pad_state& state, pad_button which ) {

		return ( state.buttons & pad_bit ( which ) ) != 0;

	}

	inline float pad_value ( const pad_state& state, pad_axis which ) {

		int32_t at = static_cast < int32_t > ( which );

		return at >= 0 && at < static_cast < int32_t > ( pad_axis::COUNT ) ? state.axes [ at ] : 0.0f;

	}

	inline void pad_press ( pad_state& state, pad_button which, bool down ) {

		if ( down )
			state.buttons |= pad_bit ( which );
		else
			state.buttons &= ~pad_bit ( which );

	}

	inline void pad_move ( pad_state& state, pad_axis which, float value ) {

		int32_t at = static_cast < int32_t > ( which );

		if ( at >= 0 && at < static_cast < int32_t > ( pad_axis::COUNT ) )
			state.axes [ at ] = value;

	}

	inline pad_button pad_extra ( int32_t number ) {

		if ( number < 0 || number >= PAD_EXTRA_COUNT )
			return pad_button::NONE;

		return static_cast < pad_button > ( static_cast < int32_t > ( pad_button::EXTRA ) + number );

	}

	const char* pad_button_name ( pad_button which );

	const char* pad_axis_name ( pad_axis which );

	const char* pad_kind_name ( pad_kind which );

	const char* pad_family_name ( pad_family which );

	const char* pad_link_name ( pad_link which );

	pad_button pad_button_named ( const char* name );

	pad_axis pad_axis_named ( const char* name );

	void pad_hat_press ( pad_state& state, int32_t direction );

	int32_t pad_hat_direction ( const pad_state& state );

	float pad_stick ( int32_t value, int32_t least, int32_t most );

	float pad_fraction ( int32_t value, int32_t least, int32_t most );

	bool pad_same ( const pad_state& a, const pad_state& b );

}