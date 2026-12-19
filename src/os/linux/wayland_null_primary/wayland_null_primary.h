#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/linux/wayland_null/wayland_null.h"

#if defined ( __linux__ )

namespace os {

	void wayland_null_primary_request ( wayland_null_server& server, wayland_null_client& client, wayland_kind kind, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size );

	void wayland_null_primary_select ( wayland_null_server& server, int32_t socket, uint32_t source, const stock::list < stock::text >& kinds, const stock::text& words, bool ours );

	void wayland_null_primary_offer ( wayland_null_server& server, wayland_null_client& client );

	void wayland_null_primary_receive ( wayland_null_server& server, const stock::text& kind, int32_t file );

	void wayland_null_primary_order ( wayland_null_server& server, const wayland_null_order& order );

	void wayland_null_primary_gone ( wayland_null_server& server, int32_t socket );

}

#endif