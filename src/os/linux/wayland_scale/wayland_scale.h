#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/linux/wayland/wayland.h"
#include "os/window/window/window.h"
#include "os/window/monitors/monitors.h"

#if defined ( __linux__ )

#define WAYLAND_FRACTION_ONE 120
#define WAYLAND_DPI_ONE 96.0f

namespace os {

	void wayland_scale_start ( wayland_link& link );

	void wayland_output_bind ( wayland_link& link, const wayland_global& global );

	void wayland_output_gone ( wayland_link& link, uint32_t name );

	wayland_output* wayland_output_of ( wayland_link& link, uint32_t id );

	void wayland_output_event ( wayland_link& link, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size );

	void wayland_surface_event ( wayland_link& link, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size );

	void wayland_fraction_event ( wayland_link& link, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size );

	void wayland_scale_view ( wayland_link& link, wayland_view& view );

	void wayland_scale_drop ( wayland_link& link, wayland_view& view );

	float wayland_scale_guess ( const wayland_link& link );

	float wayland_scale_of ( const wayland_link& link, const wayland_view& view );

	void wayland_scale_apply ( wayland_link& link, wayland_view& view );

	void wayland_scale_all ( wayland_link& link );

	uint32_t wayland_dpi ( float scale );

	int32_t wayland_physical ( int32_t logical, float scale );

	int32_t wayland_logical ( int32_t physical, float scale );

	int32_t wayland_point ( uint32_t fixed, float scale );

	void wayland_scale_frame ( wayland_link& link, wayland_view& view, int32_t width, int32_t height );

	void wayland_window_size ( wayland_link& link, window* on, uint32_t kind, int32_t width, int32_t height );

	void wayland_monitor ( const wayland_link& link, monitor& out );

}

#endif