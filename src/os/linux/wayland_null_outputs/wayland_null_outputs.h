#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/linux/wayland_null/wayland_null.h"

#if defined ( __linux__ )

#define WAYLAND_NULL_MILLIMETERS_WIDE 527u
#define WAYLAND_NULL_MILLIMETERS_HIGH 296u
#define WAYLAND_NULL_REFRESH 60000u
#define WAYLAND_NULL_OUTPUT_VERSION 4u
#define WAYLAND_NULL_OUTPUT_LABEL "NULL-1"

namespace os {

	void wayland_null_outputs_start ( wayland_null_server& server );

	wayland_null_output* wayland_null_output_of ( wayland_null_server& server, uint32_t name );

	wayland_null_bound* wayland_null_bound_of ( wayland_null_client& client, uint32_t name );

	void wayland_null_announce ( wayland_null_client& client, const wayland_null_output& output );

	void wayland_null_output_bind ( wayland_null_server& server, wayland_null_client& client, uint32_t name, uint32_t version, uint32_t id );

	void wayland_null_output_send ( wayland_null_client& client, const wayland_null_output& output, const wayland_null_bound& bound, bool all );

	void wayland_null_output_request ( wayland_null_server& server, wayland_null_client& client, wayland_kind kind, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size );

	void wayland_null_output_order ( wayland_null_server& server, const wayland_null_order& order );

	void wayland_null_output_scaled ( wayland_null_server& server, wayland_null_client& client );

	void wayland_null_surface_enter ( wayland_null_client& client, wayland_null_surface& surface, uint32_t bound );

}

#endif