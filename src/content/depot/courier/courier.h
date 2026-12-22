#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "content/depot/speaking/speaking.h"
#include "os/network/tcp/tcp.h"
#include "os/threading/locks/locks.h"

#define COURIER_KEPT_MOST 8
#define COURIER_CONNECT 2000000000ll
#define COURIER_STUCK 5000000000ll
#define COURIER_CHUNK 262144

namespace content {

	enum class courier_said : int32_t {

		UNUSED,
		FINE,
		MISSING,
		FULL,
		AWAY,
		REFUSED

	};

	struct courier_line {

		stock::text place;
		stock::text root;
		os::tcp_socket socket;

	};

	struct courier_state {

		os::lock lock;
		stock::list < courier_line >* idle = nullptr;
		stock::atomic < int32_t > said;
		stock::atomic < int32_t > opened;

	};

	extern courier_state courier_now;

	void courier_close ( );

	courier_said courier_take ( const stock::text& place, const stock::text& root, const cache_key& key, stock::list < uint8_t >& out );

	courier_said courier_put ( const stock::text& place, const stock::text& root, const cache_key& key, const stock::list < uint8_t >& bytes );

	courier_said courier_figures ( const stock::text& place, const stock::text& root, speaking_figures& out );

	courier_said courier_ask ( const stock::text& place, const stock::text& root, const speaking_head& head, const uint8_t* body, int32_t size, stock::list < uint8_t >& out );

	courier_said courier_talk ( courier_line& line, const speaking_head& head, const uint8_t* body, int32_t size, stock::list < uint8_t >& out );

	courier_said courier_open ( courier_line& line );

	bool courier_join ( courier_line& line, const stock::list < os::net_address >& places, uint16_t port );

	bool courier_find ( const stock::text& place, const stock::text& root, courier_line& out );

	void courier_keep ( const courier_line& line );

	stock::text courier_words ( const stock::text& place );

}