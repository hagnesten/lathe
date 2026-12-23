#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/linux/wayland/wayland.h"

#if defined ( __linux__ )

#define WAYLAND_SEAT_TOUCH 4u
#define WAYLAND_TOOL_ERASER 0x141u
#define WAYLAND_TOOL_MOUSE 0x146u
#define WAYLAND_TOOL_LENS 0x147u
#define WAYLAND_BUTTON_STYLUS 0x14Bu
#define WAYLAND_TOOL_PRESSURE 2u
#define WAYLAND_TOOL_PRESSURE_FULL 65535.0f
#define WAYLAND_FIXED 256.0f

namespace os {

	void wayland_contacts_start ( wayland_link& link );

	void wayland_contacts_seat ( wayland_link& link );

	bool wayland_contacts_event ( wayland_link& link, wayland_kind kind, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size );

	void wayland_touch_event ( wayland_link& link, uint32_t opcode, const uint8_t* body, int32_t size );

	void wayland_touch_note ( wayland_link& link, uint32_t id, event_kind kind, uint32_t milliseconds, const uint8_t* body, int32_t size, int32_t at );

	void wayland_tool_event ( wayland_link& link, wayland_tool& tool, uint32_t opcode, const uint8_t* body, int32_t size );

	void wayland_tool_frame ( wayland_link& link, wayland_tool& tool, uint32_t milliseconds );

	wayland_tool* wayland_tool_of ( wayland_link& link, uint32_t id );

	void wayland_contacts_leave ( wayland_link& link, uint32_t surface );

}

#endif