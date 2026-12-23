#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "os/devices/pads/pad_state/pad_state.h"

#define EVDEV_EVENT_SIZE 24
#define EVDEV_SYNC 0x00
#define EVDEV_KEY 0x01
#define EVDEV_ABSOLUTE 0x03
#define EVDEV_FORCE 0x15
#define EVDEV_SYNC_REPORT 0
#define EVDEV_SYNC_DROPPED 3
#define EVDEV_KINDS 0x20
#define EVDEV_KEYS 0x300
#define EVDEV_AXES 0x40
#define EVDEV_FORCES 0x80
#define EVDEV_PROPERTIES 0x20
#define EVDEV_PROPERTY_ACCELEROMETER 6
#define EVDEV_BUS_USB 0x03
#define EVDEV_BUS_BLUETOOTH 0x05
#define EVDEV_VENDOR_MICROSOFT 0x045E

#define EVDEV_KEY_MENU 0x8B
#define EVDEV_KEY_BACK 0x9E
#define EVDEV_KEY_RECORD 0xA7
#define EVDEV_KEY_HOMEPAGE 0xAC
#define EVDEV_BUTTON_FIRST 0x100
#define EVDEV_BUTTON_JOYSTICK 0x120
#define EVDEV_BUTTON_JOYSTICK_END 0x130
#define EVDEV_BUTTON_SOUTH 0x130
#define EVDEV_BUTTON_EAST 0x131
#define EVDEV_BUTTON_C 0x132
#define EVDEV_BUTTON_NORTH 0x133
#define EVDEV_BUTTON_WEST 0x134
#define EVDEV_BUTTON_Z 0x135
#define EVDEV_BUTTON_LEFT_SHOULDER 0x136
#define EVDEV_BUTTON_RIGHT_SHOULDER 0x137
#define EVDEV_BUTTON_LEFT_TRIGGER 0x138
#define EVDEV_BUTTON_RIGHT_TRIGGER 0x139
#define EVDEV_BUTTON_SELECT 0x13A
#define EVDEV_BUTTON_START 0x13B
#define EVDEV_BUTTON_MODE 0x13C
#define EVDEV_BUTTON_LEFT_STICK 0x13D
#define EVDEV_BUTTON_RIGHT_STICK 0x13E
#define EVDEV_BUTTON_WHEEL 0x150
#define EVDEV_BUTTON_DPAD_UP 0x220
#define EVDEV_BUTTON_DPAD_DOWN 0x221
#define EVDEV_BUTTON_DPAD_LEFT 0x222
#define EVDEV_BUTTON_DPAD_RIGHT 0x223
#define EVDEV_BUTTON_EXTRA_FIRST 0x2C0

#define EVDEV_AXIS_X 0x00
#define EVDEV_AXIS_Y 0x01
#define EVDEV_AXIS_Z 0x02
#define EVDEV_AXIS_RX 0x03
#define EVDEV_AXIS_RY 0x04
#define EVDEV_AXIS_RZ 0x05
#define EVDEV_AXIS_THROTTLE 0x06
#define EVDEV_AXIS_RUDDER 0x07
#define EVDEV_AXIS_WHEEL 0x08
#define EVDEV_AXIS_GAS 0x09
#define EVDEV_AXIS_BRAKE 0x0A
#define EVDEV_AXIS_HAT_X 0x10
#define EVDEV_AXIS_HAT_Y 0x11

#define EVDEV_FORCE_RUMBLE 0x50
#define EVDEV_FORCE_CONSTANT 0x52
#define EVDEV_FORCE_SPRING 0x53
#define EVDEV_FORCE_DAMPER 0x55
#define EVDEV_FORCE_GAIN 0x60
#define EVDEV_FORCE_RIGHT 0xC000
#define EVDEV_TRIGGER_PRESSED 0.12f
#define EVDEV_LONGEST_RUMBLE 32767

namespace os {

	enum class evdev_use : int8_t {

		NONE,
		STICK,
		STICK_FLIPPED,
		TRIGGER,
		HAT_X,
		HAT_Y

	};

	struct evdev_event {

		int64_t seconds = 0;
		int64_t microseconds = 0;
		uint16_t type = 0;
		uint16_t code = 0;
		int32_t value = 0;

	};

	struct evdev_range {

		int32_t value = 0;
		int32_t least = 0;
		int32_t most = 0;
		int32_t fuzz = 0;
		int32_t flat = 0;
		int32_t resolution = 0;

	};

	struct evdev_id {

		uint16_t bus = 0;
		uint16_t vendor = 0;
		uint16_t product = 0;
		uint16_t version = 0;

	};

	struct evdev_rumble_effect {

		uint16_t type = EVDEV_FORCE_RUMBLE;
		int16_t id = -1;
		uint16_t direction = 0;
		uint16_t trigger_button = 0;
		uint16_t trigger_interval = 0;
		uint16_t replay_length = 0;
		uint16_t replay_delay = 0;
		uint16_t padding = 0;
		uint16_t strong = 0;
		uint16_t weak = 0;
		uint8_t rest [ 28 ] = { };

	};

	struct evdev_condition {

		uint16_t right_most = 65535;
		uint16_t left_most = 65535;
		int16_t right = 0;
		int16_t left = 0;
		uint16_t dead = 0;
		int16_t center = 0;

	};

	struct evdev_pull_effect {

		uint16_t type = 0;
		int16_t id = -1;
		uint16_t direction = EVDEV_FORCE_RIGHT;
		uint16_t trigger_button = 0;
		uint16_t trigger_interval = 0;
		uint16_t replay_length = 0;
		uint16_t replay_delay = 0;
		uint16_t padding = 0;

		union {

			int16_t level;
			evdev_condition held [ 2 ];
			uint64_t rest [ 4 ] = { };

		};

	};

	struct evdev_abilities {

		evdev_id id;
		stock::text name;
		uint8_t kinds [ EVDEV_KINDS / 8 ] = { };
		uint8_t keys [ EVDEV_KEYS / 8 ] = { };
		uint8_t axes [ EVDEV_AXES / 8 ] = { };
		uint8_t forces [ EVDEV_FORCES / 8 ] = { };
		uint8_t properties [ EVDEV_PROPERTIES / 8 ] = { };
		evdev_range ranges [ EVDEV_AXES ];

	};

	struct evdev_axis {

		evdev_use use = evdev_use::NONE;
		pad_axis axis = pad_axis::NONE;
		pad_button button = pad_button::NONE;
		pad_button minus = pad_button::NONE;
		pad_button plus = pad_button::NONE;

	};

	struct evdev_layout {

		pad_button buttons [ EVDEV_KEYS ] = { };
		evdev_axis axes [ EVDEV_AXES ];
		bool rumble = false;
		bool pulls [ PAD_PULLS ] = { };

	};

	static_assert ( sizeof ( evdev_event ) == EVDEV_EVENT_SIZE, "an input event is 24 bytes" );

	static_assert ( sizeof ( evdev_range ) == 24, "an axis range is 24 bytes" );

	static_assert ( sizeof ( evdev_id ) == 8, "a device id is 8 bytes" );

	static_assert ( sizeof ( evdev_pull_effect ) == 48 && sizeof ( evdev_rumble_effect ) == 48, "a force effect is 48 bytes" );

	inline constexpr uint16_t evdev_pulls [ PAD_PULLS ] = { EVDEV_FORCE_CONSTANT, EVDEV_FORCE_SPRING, EVDEV_FORCE_DAMPER };

	bool evdev_bit ( const uint8_t* bits, int32_t room, int32_t code );

	void evdev_bit_set ( uint8_t* bits, int32_t room, int32_t code );

	bool evdev_has_key ( const evdev_abilities& abilities, int32_t code );

	bool evdev_has_axis ( const evdev_abilities& abilities, int32_t code );

	bool evdev_is_pad ( const evdev_abilities& abilities );

	bool evdev_positional ( const evdev_abilities& abilities );

	pad_family evdev_family ( const evdev_abilities& abilities );

	pad_kind evdev_kind ( const evdev_abilities& abilities );

	void evdev_describe ( const evdev_abilities& abilities, pad_info& info, evdev_layout& layout );

	void evdev_apply ( const evdev_layout& layout, const evdev_abilities& abilities, const evdev_event& event, pad_state& state );

	void evdev_resync ( const evdev_layout& layout, const evdev_abilities& abilities, const uint8_t* keys_down, pad_state& state );

	int32_t evdev_unpack ( const uint8_t* bytes, int32_t size, evdev_event* out, int32_t room );

	evdev_rumble_effect evdev_rumble ( float low, float high, int64_t lasting, int16_t id );

	evdev_pull_effect evdev_pull ( pad_pull which, float strength, int16_t id );

}