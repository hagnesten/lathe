#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/linux/kernel/kernel.h"
#include "os/linux/sound/sound.h"

#if defined ( __linux__ )

#define LINUX_MESSAGE_DONT_WAIT 0x40
#define LINUX_MESSAGE_NO_SIGNAL 0x4000
#define LINUX_PULSE_SYSTEM "/var/run/pulse/native"
#define LINUX_PULSE_WAIT 3000000000ll
#define LINUX_PULSE_READ_ROOM 65536
#define LINUX_PULSE_KEEP_ROOM 65536
#define LINUX_PULSE_COOKIE_MOST 4096

namespace os {

	struct pulse_place {

		char path [ LINUX_LOCAL_PATH_ROOM ] = { };

	};

	extern pulse_place pulse_place_now;

	void linux_pulse_address ( stock::list < stock::text >& paths );

	void linux_pulse_cookie ( uint8_t* cookie );

	bool linux_pulse_connect ( pulse_link& link );

	void linux_pulse_disconnect ( pulse_link& link );

	bool linux_pulse_send ( pulse_link& link, const void* data, int64_t size );

	int32_t linux_pulse_fill ( pulse_link& link, int64_t nanoseconds );

	bool linux_pulse_take ( pulse_link& link, pulse_packet& packet );

	int32_t linux_pulse_receive ( pulse_link& link, pulse_packet& packet, int64_t nanoseconds );

	bool linux_pulse_ask ( pulse_link& link, const stock::list < uint8_t >& command, uint32_t tag, pulse_packet& reply );

	uint32_t linux_pulse_tag ( pulse_link& link );

	bool linux_pulse_list ( pulse_link& link, bool sinks, stock::list < pulse_device_info >& out );

	bool linux_pulse_server ( pulse_link& link, pulse_server_info& out );

	int32_t linux_pulse_devices ( sound_flow flow, stock::list < sound_device_facts >& found );

	int32_t linux_pulse_open ( sound_stream& stream, const char* device, int32_t period_frames );

	void linux_pulse_handle ( sound_stream& stream, pulse_packet& packet, bool running );

	void linux_pulse_deliver ( sound_stream& stream, const uint8_t* data, int32_t size );

	void linux_pulse_write ( sound_stream& stream );

	bool linux_pulse_cork ( sound_stream& stream, bool cork );

	void linux_pulse_apply_wanted ( sound_stream& stream, bool& running );

	void linux_pulse_ask_latency ( sound_stream& stream, int64_t now );

	void linux_pulse_run ( sound_stream& stream );

	void linux_pulse_close ( sound_stream& stream );

}

#endif