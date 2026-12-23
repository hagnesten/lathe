#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/linux/wayland_null/wayland_null.h"
#include "os/window/window_events/window_events.h"

#if defined ( __linux__ )

namespace os {

	void wayland_null_contacts_request ( wayland_null_client& client, wayland_kind kind, uint32_t id );

	void wayland_null_contacts_order ( wayland_null_client& client, const wayland_null_order& order, uint32_t time );

	void wayland_null_finger ( wayland_null_client& client, const wayland_null_order& order, uint32_t time );

	void wayland_null_stylus ( wayland_null_client& client, const wayland_null_order& order, uint32_t time );

	void wayland_null_tell ( wayland_null_client& client, uint32_t object, uint32_t opcode, const uint32_t* words, int32_t count );

}

#endif