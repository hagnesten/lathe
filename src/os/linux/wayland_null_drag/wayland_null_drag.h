#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/linux/wayland_null/wayland_null.h"

#if defined ( __linux__ )

#define WAYLAND_NULL_DRAG_KINDS 3

namespace os {

	extern const char* const wayland_null_drag_kinds [ WAYLAND_NULL_DRAG_KINDS ];

	void wayland_null_drag_order ( wayland_null_server& server, const wayland_null_order& order );

	bool wayland_null_drag_request ( wayland_null_server& server, wayland_null_client& client, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size );

}

#endif