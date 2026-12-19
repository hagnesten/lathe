#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "os/linux/wayland/wayland.h"
#include "os/window/window/window.h"

#if defined ( __linux__ )

#define WAYLAND_TEXT_HINT_NONE 0u
#define WAYLAND_TEXT_PURPOSE_NORMAL 0u

namespace os {

	void wayland_text_start ( wayland_link& link );

	void wayland_text_event ( wayland_link& link, uint32_t opcode, const uint8_t* body, int32_t size );

	void wayland_text_done ( wayland_link& link );

	void wayland_text_end ( window* on );

	void wayland_text_enable ( wayland_link& link, window* on, bool enabled );

	void wayland_text_area ( wayland_link& link, window* on, int32_t x, int32_t y, int32_t width, int32_t height );

	void wayland_text_commit ( wayland_link& link );

}

#endif