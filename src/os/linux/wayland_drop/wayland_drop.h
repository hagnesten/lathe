#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/linux/wayland/wayland.h"

#if defined ( __linux__ )

#define WAYLAND_DROP_COPY 1u
#define WAYLAND_DROP_WAIT 2000000000ll
#define WAYLAND_DROP_MOST 16777216ll

namespace os {

	void wayland_drop_event ( wayland_link& link, uint32_t opcode, const uint8_t* body, int32_t size );

	void wayland_drop_enter ( wayland_link& link, const uint8_t* body, int32_t size );

	void wayland_drop_place ( wayland_link& link, uint32_t x, uint32_t y );

	void wayland_drop_take ( wayland_link& link );

	void wayland_drop_forget ( wayland_link& link );

}

#endif