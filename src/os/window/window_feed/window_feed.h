#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/window/window/window.h"

#define WINDOW_FEED_IME_UNITS 256

namespace os {

	enum class window_size_kind : int32_t {

		RESTORED,
		MINIMIZED,
		MAXIMIZED

	};

	struct window_feed_ime {

		uint16_t building [ WINDOW_FEED_IME_UNITS ] = { };
		uint16_t result [ WINDOW_FEED_IME_UNITS ] = { };
		int32_t building_size = 0;
		int32_t result_size = 0;
		int32_t cursor = 0;

	};

	extern window_feed_ime window_feed_ime_now;

	struct window_ime_place {

		int32_t x = 0;
		int32_t y = 0;
		uint32_t style = 0;
		int32_t area [ 4 ] = { 0, 0, 0, 0 };
		int32_t below_x = 0;
		int32_t below_y = 0;
		uint32_t candidate_style = 0;

	};

	bool window_feed_composition_start ( window* to );

	bool window_feed_composition ( window* to, const char* building, int32_t caret, const char* result );

	bool window_feed_composition_end ( window* to );

	bool window_ime_place_read ( const window* on, window_ime_place& out );

	int32_t window_feed_units ( const char* letters, int32_t points );

	int32_t window_feed_ime_read ( void* context, uint32_t which, void* out, uint32_t size );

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