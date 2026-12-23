#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/window/window/window.h"
#include "os/window/keys/keys.h"
#include "os/window/window_events/window_events.h"
#include "os/devices/pads/pad_reader/pad_reader.h"
#include "input/stamps/stamps.h"

#define DEVICES_PADS PAD_HUB_SEATS
#define DEVICES_KEYS static_cast < int32_t > ( os::key::COUNT )
#define DEVICES_TURN_LONGEST 50000000ll
#define DEVICES_MOUSE static_cast < int32_t > ( os::mouse_button::COUNT )

#define DEVICES_SCREEN 64
#define DEVICES_GESTURES static_cast < int32_t > ( input::gesture::COUNT )
#define DEVICES_SPANS static_cast < int32_t > ( input::gesture_axis::COUNT )

namespace input {

	enum class gesture : uint8_t {

		TAP,
		DOUBLE_TAP,
		LONG_PRESS,
		SWIPE_LEFT,
		SWIPE_RIGHT,
		SWIPE_UP,
		SWIPE_DOWN,
		COUNT

	};

	enum class gesture_axis : uint8_t {

		SPREAD,
		TWIST,
		COUNT

	};

	struct touch_state {

		bool gestures [ DEVICES_GESTURES ] = { };
		float spans [ DEVICES_SPANS ] = { };
		bool presses [ DEVICES_SCREEN ] = { };
		float sticks [ DEVICES_SCREEN * 2 ] = { };

	};

	struct device_state {

		bool keys [ DEVICES_KEYS ] = { };
		bool mouse [ DEVICES_MOUSE ] = { };
		os::pad_state pads [ DEVICES_PADS ];
		bool connected [ DEVICES_PADS ] = { };
		touch_state touch;

	};

	struct device_frame : device_state {

		os::pad_family families [ DEVICES_PADS ] = { };
		int64_t turned_at [ DEVICES_PADS ] = { };
		change_log changes;

	};

	void devices_sample ( const os::window* shown, const os::pad_readings& pads, int64_t now, device_frame& out );

	void devices_pad_reported ( const os::pad_report& one, int64_t time, device_frame& out );

	void devices_pad ( const os::pad_state& before, const os::pad_state& after, int32_t pad, int64_t now, change_log& log );

	void devices_turn ( const os::pad_state& after, int32_t pad, int64_t now, device_frame& out );

	void devices_apply ( device_state& to, const device_change& one, bool forward );

	os::key devices_key_named ( const char* name );

	os::mouse_button devices_mouse_named ( const char* name );

	const char* devices_mouse_name ( os::mouse_button which );

	int32_t devices_gesture_named ( const char* name );

	const char* devices_gesture_name ( int32_t which );

	int32_t devices_span_named ( const char* name );

	const char* devices_span_name ( int32_t which );

}