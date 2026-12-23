#pragma once

#include "tests/suite/suite.h"
#include "input/devices/devices.h"
#include "os/devices/pads/pad_hub/pad_hub.h"

#define PAD_HUB_TEST_SECOND 1000000000ll

namespace tests {

	struct pad_hub_fake {

		bool connected [ XINPUT_SLOTS ] = { };
		os::xinput_report reports [ XINPUT_SLOTS ];
		os::xinput_motors motors [ XINPUT_SLOTS ];
		uint8_t subtype = XINPUT_SUBTYPE_GAMEPAD;
		uint16_t flags = XINPUT_CAPS_WIRELESS;
		uint8_t battery_type = XINPUT_BATTERY_NIMH;
		uint8_t battery_level = 2;
		int32_t asks [ XINPUT_SLOTS ] = { };
		int32_t motor_calls = 0;

	};

	extern pad_hub_fake pad_hub_faked;

	uint32_t __stdcall pad_hub_fake_state ( uint32_t slot, os::xinput_report* out );

	uint32_t __stdcall pad_hub_fake_set ( uint32_t slot, os::xinput_motors* motors );

	uint32_t __stdcall pad_hub_fake_abilities ( uint32_t slot, uint32_t flags, os::xinput_abilities* out );

	uint32_t __stdcall pad_hub_fake_battery ( uint32_t slot, uint8_t kind, os::xinput_battery* out );

	void pad_hub_fake_attach ( os::pad_hub& hub );

	void pads_xinput_reads_every_control ( check& report );

	void pads_xinput_describes_kinds_and_batteries ( check& report );

	void pads_hub_follows_plugs_presses_and_rumble ( check& report );

	void pads_presses_between_frames_keep_their_moments ( check& report );

	void pads_that_pour_in_keep_every_press ( check& report );

	void pads_hub_opens_the_system_reader ( check& report );

	void pad_hub_tests ( suite& into );

}