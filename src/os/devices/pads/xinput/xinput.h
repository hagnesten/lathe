#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/devices/pads/pad_state/pad_state.h"

#define XINPUT_SLOTS 4
#define XINPUT_DPAD_UP 0x0001u
#define XINPUT_DPAD_DOWN 0x0002u
#define XINPUT_DPAD_LEFT 0x0004u
#define XINPUT_DPAD_RIGHT 0x0008u
#define XINPUT_START 0x0010u
#define XINPUT_BACK 0x0020u
#define XINPUT_LEFT_THUMB 0x0040u
#define XINPUT_RIGHT_THUMB 0x0080u
#define XINPUT_LEFT_SHOULDER 0x0100u
#define XINPUT_RIGHT_SHOULDER 0x0200u
#define XINPUT_A 0x1000u
#define XINPUT_B 0x2000u
#define XINPUT_X 0x4000u
#define XINPUT_Y 0x8000u
#define XINPUT_TRIGGER_THRESHOLD 30
#define XINPUT_FLAG_GAMEPAD 0x1u
#define XINPUT_CAPS_FORCE 0x0001u
#define XINPUT_CAPS_WIRELESS 0x0002u
#define XINPUT_SUBTYPE_UNKNOWN 0x00
#define XINPUT_SUBTYPE_GAMEPAD 0x01
#define XINPUT_SUBTYPE_WHEEL 0x02
#define XINPUT_SUBTYPE_ARCADE_STICK 0x03
#define XINPUT_SUBTYPE_FLIGHT_STICK 0x04
#define XINPUT_SUBTYPE_DANCE_PAD 0x05
#define XINPUT_SUBTYPE_GUITAR 0x06
#define XINPUT_SUBTYPE_GUITAR_ALTERNATE 0x07
#define XINPUT_SUBTYPE_DRUM_KIT 0x08
#define XINPUT_SUBTYPE_GUITAR_BASS 0x0B
#define XINPUT_SUBTYPE_ARCADE_PAD 0x13
#define XINPUT_BATTERY_DISCONNECTED 0x00
#define XINPUT_BATTERY_WIRED 0x01
#define XINPUT_BATTERY_ALKALINE 0x02
#define XINPUT_BATTERY_NIMH 0x03
#define XINPUT_BATTERY_UNKNOWN 0xFF
#define XINPUT_BATTERY_FULL 0x03
#define XINPUT_GAMEPAD_BATTERY 0x00
#define XINPUT_NOT_CONNECTED 1167u

namespace os {

	struct xinput_gamepad {

		uint16_t buttons = 0;
		uint8_t left_trigger = 0;
		uint8_t right_trigger = 0;
		int16_t left_x = 0;
		int16_t left_y = 0;
		int16_t right_x = 0;
		int16_t right_y = 0;

	};

	struct xinput_report {

		uint32_t packet = 0;
		xinput_gamepad pad;

	};

	struct xinput_motors {

		uint16_t low = 0;
		uint16_t high = 0;

	};

	struct xinput_abilities {

		uint8_t type = 0;
		uint8_t subtype = 0;
		uint16_t flags = 0;
		xinput_gamepad pad;
		xinput_motors motors;

	};

	struct xinput_battery {

		uint8_t type = 0;
		uint8_t level = 0;

	};

	void xinput_read ( const xinput_gamepad& raw, pad_kind kind, pad_state& state );

	pad_kind xinput_kind ( uint8_t subtype );

	void xinput_describe ( const xinput_abilities& abilities, pad_info& info );

	void xinput_read_battery ( const xinput_battery& battery, pad_state& state );

	xinput_motors xinput_motors_for ( float low, float high );

}