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

}