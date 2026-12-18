#pragma once

#include "stock/essentials/integers/integers.h"

namespace os {

	struct window;

	enum class cursor_shape : int32_t {

		ARROW,
		TEXT,
		HAND,
		RESIZE_HORIZONTAL,
		RESIZE_VERTICAL,
		RESIZE_DIAGONAL_DOWN,
		RESIZE_DIAGONAL_UP,
		RESIZE_ALL,
		CROSSHAIR,
		WAIT,
		PROGRESS,
		NOT_ALLOWED,
		HIDDEN,
		CUSTOM,
		COUNT

	};

	struct cursor {

		void* handle = nullptr;
		int32_t width = 0;
		int32_t height = 0;
		int32_t hot_x = 0;
		int32_t hot_y = 0;

	};

	cursor* cursor_make ( const uint32_t* pixels, int32_t width, int32_t height, int32_t hot_x, int32_t hot_y );

	void cursor_free ( cursor* freed );

	bool cursor_read ( const cursor* read, int32_t& width, int32_t& height, int32_t& hot_x, int32_t& hot_y );

	void* cursor_system ( cursor_shape shape );

	void window_set_cursor ( window* on, cursor_shape shape );

	void window_set_custom_cursor ( window* on, cursor* chosen );

	void window_apply_cursor ( window* on );

}