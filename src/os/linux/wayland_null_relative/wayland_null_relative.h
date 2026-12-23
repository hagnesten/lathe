#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/linux/wayland_null/wayland_null.h"

#if defined ( __linux__ )

namespace os {

	void wayland_null_relative_request ( wayland_null_client& client, wayland_kind kind, uint32_t opcode, const uint8_t* body, int32_t size );

	void wayland_null_relative_order ( wayland_null_client& client, const wayland_null_order& order, uint32_t time );

}

#endif