#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/window/window/window.h"
#include "os/window/keys/keys.h"
#include "os/window/window_events/window_events.h"
#include "os/devices/pads/pad_hub/pad_hub.h"
#include "input/stamps/stamps.h"

#define DEVICES_PADS PAD_HUB_SEATS
#define DEVICES_KEYS static_cast < int32_t > ( os::key::COUNT )
#define DEVICES_MOUSE static_cast < int32_t > ( os::mouse_button::COUNT )

namespace input {

	struct device_frame {

		bool keys [ DEVICES_KEYS ] = { };
		bool mouse [ DEVICES_MOUSE ] = { };
		os::pad_state pads [ DEVICES_PADS ];
		bool connected [ DEVICES_PADS ] = { };
		change_log changes;

	};

	void devices_sample ( const os::window* shown, const os::pad_hub* hub, device_frame& out );

	os::key devices_key_named ( const char* name );

	os::mouse_button devices_mouse_named ( const char* name );

	const char* devices_mouse_name ( os::mouse_button which );

}