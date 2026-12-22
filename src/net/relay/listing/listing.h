#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "net/relay/notes/notes.h"
#include "net/relay/rooms/rooms.h"

#define LISTING_LOOKS_MOST 600

namespace net {

	void listing_keep ( relay_room& room, const note& given );

	void listing_look ( relay& of, const note& asked, const os::net_address& from, int64_t now, stock::list < relay_sent >& out );

}