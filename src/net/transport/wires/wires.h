#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "os/network/addresses/addresses.h"
#include "os/network/sockets/sockets.h"
#include "net/relay/routes/routes.h"

#define WIRES_HUB_FIRST_PORT 40000
#define WIRES_HUB_BOXES_MOST 20000
#define WIRES_HUB_WAITING_MOST 65536

namespace net {

	enum class wire_kind : uint8_t {

		NONE,
		SOCKET,
		HUB

	};

	struct hub_datagram {

		os::net_address from;
		stock::list < uint8_t > bytes;

	};

	struct hub_box {

		os::net_address address;
		stock::list < hub_datagram > waiting;
		int32_t read = 0;
		bool open = false;
		bool guarded = false;
		stock::list < os::net_address > spoken;

	};

	struct wire_hub {

		stock::list < hub_box > boxes;
		int64_t carried = 0;
		int64_t undelivered = 0;

	};

	struct net_wire {

		wire_kind kind = wire_kind::NONE;
		os::udp_socket socket;
		wire_hub* hub = nullptr;
		int32_t box = -1;
		os::net_address address;
		route through;

	};

	bool wire_open_socket ( net_wire& out, const os::net_address& at, os::socket_error& why );

	bool wire_open_hub ( net_wire& out, wire_hub& hub );

	void wire_update ( net_wire& on, int64_t now );

	bool wire_put ( net_wire& on, const os::net_address& to, const uint8_t* bytes, int32_t size );

	bool wire_take ( net_wire& on, uint8_t* into, int32_t room, int32_t& got, os::net_address& from );

	bool wire_send ( net_wire& on, const os::net_address& to, const uint8_t* bytes, int32_t size );

	bool wire_receive ( net_wire& on, uint8_t* into, int32_t room, int32_t& got, os::net_address& from );

	bool wire_is_open ( const net_wire& of );

	void wire_close ( net_wire& of );

	bool hub_admits ( const hub_box& box, const os::net_address& from );

	int32_t hub_box_of ( const wire_hub& hub, const os::net_address& at );

}