#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "stock/strings/text/text.h"
#include "stock/containers/list/list.h"
#include "os/threading/threads/threads.h"
#include "os/window/window/window.h"

#define WINDOW_PEER_WAIT 5000000000ll
#define WINDOW_PEER_TICK 10000000ll
#define WINDOW_PEER_UTF8 0x1u
#define WINDOW_PEER_STRING 0x2u

namespace os {

	struct window_peer {

		void* link = nullptr;
		uint32_t window = 0;
		uint32_t offered = 0;
		uint32_t target = 0;
		bool primary = false;
		bool fetched = false;
		int64_t slow = 0;
		uint32_t drag_to = 0;
		int32_t drag_x = 0;
		int32_t drag_y = 0;
		int32_t drag_types = 1;
		bool drag_drop = true;
		bool drag_status = false;
		bool drag_accepted = false;
		uint32_t drag_action = 0;
		bool drag_finished = false;
		bool drag_success = false;
		uint32_t drag_done_action = 0;
		uint32_t drag_copy = 0;
		int32_t drag_asked = 0;
		stock::text words;
		stock::text pasted;
		thread worker;
		stock::atomic < int32_t > leaving;
		stock::atomic < int32_t > finished;
		stock::atomic < int32_t > answered;

	};

	struct window_hold {

		void* link = nullptr;

	};

	bool window_hold_begin ( window_hold& hold );

	void window_hold_end ( window_hold& hold );

	bool window_peer_start ( window_peer& peer );

	void window_peer_stop ( window_peer& peer );

	bool window_peer_copy ( window_peer& peer, const stock::text& words, uint32_t offered );

	int64_t window_peer_patience ( int64_t nanoseconds );

	bool window_peer_paste ( window_peer& peer, uint32_t offered, stock::text& out );

	bool window_peer_offers_text ( window_peer& peer );

	bool window_peer_icon ( window_peer& peer, const window* on, stock::list < uint32_t >& out );

	bool window_peer_key ( window_peer& peer, const window* to, uint8_t keycode, uint32_t state, bool down );

	bool window_peer_remap ( uint8_t keycode, const uint32_t* keysyms, int32_t count );

	bool window_peer_remap_undo ( );

	bool window_peer_private ( window_peer& peer );

	bool window_peer_monitor ( window_peer& peer, const char* name, int32_t x, int32_t y, int32_t width, int32_t height, bool primary );

	bool window_peer_monitor_drop ( window_peer& peer, const char* name );

	bool window_peer_work_area ( window_peer& peer, const int32_t* area );

	bool window_peer_drag ( window_peer& peer, const window* to, int32_t x, int32_t y, const stock::text& uris, int32_t types, bool drop );

	bool window_peer_drag_wait ( window_peer& peer );

	bool window_peer_focus ( window_peer& peer, const window* to, bool focused );

	void window_peer_dragging ( void* given );

	bool window_peer_hear ( window_peer& peer, uint32_t type, uint32_t uris, uint8_t* event );

	void window_peer_join ( window_peer& peer );

	void window_peer_answering ( void* given );

	void window_peer_fetching ( void* given );

}