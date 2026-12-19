#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "os/linux/wayland/wayland.h"

#if defined ( __linux__ )

#define WAYLAND_PRIMARY_NAME "zwp_primary_selection_device_manager_v1"

namespace os {

	void wayland_primary_start ( wayland_link& link );

	void wayland_primary_device_event ( wayland_link& link, uint32_t opcode, const uint8_t* body, int32_t size );

	void wayland_primary_offer_event ( wayland_link& link, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size );

	void wayland_primary_source_event ( wayland_link& link, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size );

	void wayland_primary_drop ( wayland_link& link, uint32_t id );

	bool wayland_primary_held ( const wayland_link& link );

	bool wayland_primary_read ( wayland_link& link, stock::text& out );

	bool wayland_primary_write ( wayland_link& link );

}

#endif