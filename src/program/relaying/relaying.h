#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "net/relay/rooms/rooms.h"
#include "net/transport/wires/wires.h"
#include "net/transport/endpoint/endpoint.h"
#include "match/hosted/hosted.h"

#define RELAYING_WAIT 100000000ll
#define RELAYING_REPORT_EVERY 60000000000ll
#define RELAYING_ROOMS_MOST 65536
#define RELAYING_GUESTS_MOST 1023
#define RELAYING_RATE_MOST 1000000

namespace program {

	int32_t relaying_run ( const stock::list < stock::text >& arguments );

	bool relaying_option ( const stock::list < stock::text >& arguments, const char* name, int32_t most, int32_t& out, stock::text& why );

	void relaying_pass ( net::relay& of, net::net_wire& on, int64_t now );

	void relaying_loop ( net::relay& of, net::net_wire& on, int32_t seconds );

}