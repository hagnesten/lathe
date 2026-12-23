#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/linux/wayland/wayland.h"

#if defined ( __linux__ )

#define WAYLAND_LOCK_PERSISTENT 2u

namespace os {

	void wayland_relative_start ( wayland_link& link );

	bool wayland_relative_known ( const wayland_link& link );

	bool wayland_relative_hold ( wayland_link& link, const window* on );

	void wayland_relative_free ( wayland_link& link );

	void wayland_relative_event ( wayland_link& link, uint32_t opcode, const uint8_t* body, int32_t size );

}

#endif