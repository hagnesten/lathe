#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/window/window/window.h"

namespace os {

	enum class window_size_kind : int32_t {

		RESTORED,
		MINIMIZED,
		MAXIMIZED

	};

	void window_feed_close ( window* to );

	void window_feed_size ( window* to, window_size_kind kind, int32_t width, int32_t height );

	void window_feed_dpi ( window* to, uint32_t dpi );

	void window_feed_focus ( window* to, bool focused );

	void window_feed_key ( window* to, key which, bool down );

	void window_feed_text ( window* to, uint32_t unit );

	void window_feed_mouse_move ( window* to, int32_t x, int32_t y );

	void window_feed_button ( window* to, mouse_button which, bool down, int32_t x, int32_t y );

	void window_feed_wheel ( window* to, float steps, int32_t x, int32_t y );

}