#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/devices/hid/report_descriptor/report_descriptor.h"
#include "os/devices/pads/pad_layout/pad_layout.h"

#define GENERIC_USAGE_JOYSTICK HID_USAGE( HID_PAGE_DESKTOP, 0x04 )
#define GENERIC_USAGE_GAMEPAD HID_USAGE( HID_PAGE_DESKTOP, 0x05 )
#define GENERIC_USAGE_MULTI_AXIS HID_USAGE( HID_PAGE_DESKTOP, 0x08 )
#define GENERIC_USAGE_HAT HID_USAGE( HID_PAGE_DESKTOP, 0x39 )

namespace os {

	bool generic_is_pad ( uint32_t application );

	pad_source generic_source ( uint32_t usage );

	void generic_note ( pad_raw& raw, uint32_t usage, int32_t value, int32_t least, int32_t most );

	void generic_clear ( pad_raw& raw, uint32_t usage );

	bool generic_read ( const hid_layout& layout, const uint8_t* report, int32_t size, pad_raw& raw );

}