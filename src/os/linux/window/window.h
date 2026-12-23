#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "os/linux/kernel/kernel.h"
#include "os/linux/x11/x11.h"
#include "os/linux/wayland/wayland.h"
#include "os/linux/x11_xim/x11_xim.h"
#include "os/window/window/window.h"

#if defined ( __linux__ )

#define LINUX_MONITOR_ID 0x58310000ull
#define LINUX_STALE_SPAN 1000000000ll
#define LINUX_FRAME_BUFFERS 2

namespace os {

	struct linux_frame {

		uint32_t target = 0;
		int32_t width = 0;
		int32_t height = 0;
		int32_t turn = 0;
		x11_shared buffers [ LINUX_FRAME_BUFFERS ];

	};

	struct linux_clipboard {

		stock::spin lock;
		char* block = nullptr;
		int64_t size = 0;
		int64_t room = 0;
		bool held = false;
		uint32_t owner = 0;

	};

	struct linux_windows {

		x11_link* link = nullptr;
		wayland_link* wayland = nullptr;
		x11_xim* xim = nullptr;
		uint32_t dpi = 96;
		stock::list < monitor >* monitors = nullptr;
		bool monitors_known = false;
		bool monitors_changed = false;
		bool hold_refused = false;

	};

	extern linux_clipboard linux_clipboard_now;

	extern linux_clipboard linux_primary_now;

	extern linux_windows linux_windows_now;

	uint32_t linux_window_id ( const window* of );

	void linux_monitors ( stock::list < monitor >& out );

	void linux_monitors_settle ( );

	void linux_window_monitor ( window* on );

	void linux_window_hints ( x11_link& link, window* on, int32_t x, int32_t y, int32_t width, int32_t height, bool focus );

	void linux_window_event ( x11_link& link, const uint8_t* event );

	bool linux_window_hold ( window* on );

	void linux_window_free ( );

	void linux_window_key ( x11_link& link, window* on, const uint8_t* event, bool show, bool type );

	bool linux_clipboard_keep ( linux_clipboard& store, const stock::text& words );

	void linux_selection_own ( const window* owner, linux_clipboard& store, uint32_t selection );

	void linux_clipboard_answer ( x11_link& link, const uint8_t* event );

	void linux_clipboard_lost ( x11_link& link, const uint8_t* event );

	bool linux_frame_put ( x11_link& link, linux_frame& frame, const uint32_t* pixels, int32_t width, int32_t height );

	void linux_frame_drop ( x11_link& link, linux_frame& frame );

	void linux_frame_done ( uint32_t drawable, uint32_t segment );

	void linux_frame_release ( window* on );

}

#endif