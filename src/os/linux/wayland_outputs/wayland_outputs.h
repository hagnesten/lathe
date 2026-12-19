#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "os/linux/wayland/wayland.h"
#include "os/window/monitors/monitors.h"

#if defined ( __linux__ )

#define WAYLAND_MONITOR_ID 0x574C000000000000ull
#define WAYLAND_XDG_OUTPUTS_MOST 3u
#define WAYLAND_SCALE_STEPS 120.0f

namespace os {

	void wayland_outputs_start ( wayland_link& link );

	void wayland_output_bind ( wayland_link& link, const wayland_global& global );

	void wayland_output_xdg ( wayland_link& link, wayland_output& output );

	void wayland_output_gone ( wayland_link& link, uint32_t name );

	wayland_output* wayland_output_of ( wayland_link& link, uint32_t id );

	void wayland_output_event ( wayland_link& link, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size );

	void wayland_xdg_output_event ( wayland_link& link, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size );

	void wayland_output_done ( wayland_link& link );

	bool wayland_output_monitor ( const wayland_link& link, const wayland_output& output, monitor& out );

	void wayland_monitors ( const wayland_link& link, stock::list < monitor >& out );

	uint64_t wayland_primary_id ( const wayland_link& link );

	void wayland_view_monitor ( wayland_link& link, wayland_view& view );

}

#endif