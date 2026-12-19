#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "os/linux/kernel/kernel.h"
#include "os/linux/x11/x11.h"
#include "os/window/window/window.h"

#if defined ( __linux__ )

#define LINUX_MONITOR_ID 0x58310000ull
#define LINUX_STALE_SPAN 1000000000ll

namespace os {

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
		uint32_t dpi = 96;

	};

	extern linux_clipboard linux_clipboard_now;

	extern linux_windows linux_windows_now;

	uint32_t linux_window_id ( const window* of );

	void linux_window_hints ( x11_link& link, window* on, int32_t x, int32_t y, int32_t width, int32_t height, bool focus );

	void linux_window_event ( x11_link& link, const uint8_t* event );

	bool linux_clipboard_keep ( const stock::text& words );

	void linux_clipboard_answer ( x11_link& link, const uint8_t* event );

	void linux_clipboard_lost ( const uint8_t* event );

}

#endif