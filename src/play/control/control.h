#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/network/sockets/sockets.h"
#include "sdk/lathe/lathe.h"

#define CONTROL_KEPT 1024
#define CONTROL_TAKES_MOST 256

namespace play {

	struct control_desk {

		os::udp_socket ears;
		os::udp_socket mouth;
		stock::list < lathe::osc_message > waiting;
		stock::list < uint8_t > room;
		bool near = false;
		int32_t next = 0;
		int32_t lost = 0;

		control_desk ( ) = default;

		control_desk ( const control_desk& ) = delete;

		control_desk& operator = ( const control_desk& ) = delete;

		~control_desk ( );

	};

	bool control_listen ( control_desk& desk, int32_t port, bool network, stock::text& why );

	void control_close ( control_desk& desk );

	void control_gather ( control_desk& desk );

	bool control_read ( control_desk& desk, lathe::osc_message& out );

	bool control_send ( control_desk& desk, const char* to, const lathe::osc_message& one, stock::text& why );

	int32_t control_ask ( void* listener, const lathe::osc_request& asked );

}