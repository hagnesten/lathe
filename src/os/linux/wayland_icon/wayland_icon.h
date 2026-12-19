#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/linux/wayland/wayland.h"
#include "os/window/window/window.h"

#if defined ( __linux__ )

#define WAYLAND_FORMAT_ARGB 0u
#define WAYLAND_ICON_MOST 1024

namespace os {

	void wayland_icon_start ( wayland_link& link );

	bool wayland_icon_set ( wayland_link& link, window* on, const uint32_t* big, int32_t big_size, const uint32_t* small, int32_t small_size );

	void wayland_icon_apply ( wayland_link& link, wayland_view& view );

	void wayland_icon_drop ( wayland_link& link, wayland_view& view );

	bool wayland_icon_buffer ( wayland_link& link, wayland_buffer& buffer, const uint32_t* pixels, int32_t size );

	uint32_t wayland_premultiply ( uint32_t pixel );

}

#endif