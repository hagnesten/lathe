#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/threading/threads/threads.h"
#include "os/window/window/window.h"

#define WINDOW_XIM_PEER_WAIT 5000000000ll
#define WINDOW_XIM_PEER_TICK 5000000ll
#define WINDOW_XIM_PEER_PREEDIT 200
#define WINDOW_XIM_PEER_GROW 201
#define WINDOW_XIM_PEER_COMMIT 202
#define WINDOW_XIM_PEER_CONNECTED 1
#define WINDOW_XIM_PEER_OPENED 2
#define WINDOW_XIM_PEER_NEGOTIATED 3
#define WINDOW_XIM_PEER_CONTEXT 4

namespace os {

	struct window_xim_peer {

		void* link = nullptr;
		uint32_t window = 0;
		uint32_t client = 0;
		uint32_t protocol = 0;
		uint32_t more = 0;
		uint32_t connect = 0;
		uint32_t property = 0;
		bool utf8 = true;
		bool through_property = false;
		uint32_t context_window = 0;
		stock::text locale;
		stock::list < uint8_t > incoming;
		thread worker;
		stock::atomic < int32_t > leaving;
		stock::atomic < int32_t > stage;
		stock::atomic < int32_t > focused;
		stock::atomic < int32_t > forwarded;
		stock::atomic < int32_t > spot_x;
		stock::atomic < int32_t > spot_y;
		stock::atomic < int32_t > syncs;
		stock::atomic < int32_t > destroyed;

	};

	bool window_xim_peer_start ( window_xim_peer& peer, const char* name, bool utf8, bool through_property );

	void window_xim_peer_stop ( window_xim_peer& peer );

	bool window_xim_peer_wait ( window_xim_peer& peer, stock::atomic < int32_t >& value, int32_t wanted );

	void window_xim_peer_serving ( void* given );

	void window_xim_peer_request ( window_xim_peer& peer, const uint8_t* body, int32_t size );

	void window_xim_peer_key ( window_xim_peer& peer, const uint8_t* data, int32_t size );

	void window_xim_peer_send ( window_xim_peer& peer, stock::list < uint8_t >& message, bool through_property );

	void window_xim_peer_begin ( stock::list < uint8_t >& out, uint8_t opcode );

	void window_xim_peer_pair ( window_xim_peer& peer, uint8_t opcode );

	void window_xim_peer_draw ( window_xim_peer& peer, int32_t caret, int32_t first, int32_t length, const char* utf8, const char* compound );

	void window_xim_peer_attribute ( stock::list < uint8_t >& out, uint16_t id, uint16_t type, const char* name );

}