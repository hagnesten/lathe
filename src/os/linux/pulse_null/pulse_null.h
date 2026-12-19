#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/linux/kernel/kernel.h"
#include "os/threading/threads/threads.h"
#include "os/devices/sound_links/pulse_packets/pulse_packets.h"

#if defined ( __linux__ )

#define LINUX_CALL_LISTEN 50
#define LINUX_CALL_ACCEPT4 288
#define PULSE_NULL_SOCKET "pulse-null"
#define PULSE_NULL_SINK "lathe.null"
#define PULSE_NULL_SOURCE "lathe.null.monitor"
#define PULSE_NULL_RATE 48000
#define PULSE_NULL_CHANNELS 2
#define PULSE_NULL_CLIENTS 8
#define PULSE_NULL_TICK 2000000ll
#define PULSE_NULL_LATENCY 10000
#define PULSE_NULL_READ_ROOM 16384

namespace os {

	struct pulse_null_client {

		int32_t socket = -1;
		stock::list < uint8_t > in;
		int32_t in_at = 0;

	};

	struct pulse_null_stream {

		int32_t socket = -1;
		uint32_t channel = 0;
		bool output = true;
		bool corked = true;
		pulse_sample_spec spec;
		int64_t least = 0;
		int64_t target = 0;
		int64_t fragment = 0;
		int64_t written = 0;
		int64_t played = 0;
		int64_t requested = 0;
		int64_t made = 0;
		int64_t sent = 0;
		int64_t since = 0;

	};

	struct pulse_null_server {

		int32_t listener = -1;
		int32_t wake = -1;
		bool bound = false;
		stock::text path;
		thread worker;
		stock::list < pulse_null_client > clients;
		stock::list < pulse_null_stream > streams;
		uint32_t next_channel = 0;
		stock::atomic < int32_t > leaving;
		stock::atomic < int64_t > heard;
		stock::atomic < int64_t > loud;
		stock::atomic < int64_t > recorded;

	};

	struct pulse_null_place {

		pulse_null_server* server = nullptr;

	};

	extern pulse_null_place pulse_null_now;

	bool pulse_null_start ( const stock::text& folder );

	void pulse_null_stop ( );

	void pulse_null_release ( pulse_null_server* server );

	void pulse_null_thread ( void* given );

	void pulse_null_accept ( pulse_null_server& server );

	bool pulse_null_read ( pulse_null_server& server, pulse_null_client& client );

	void pulse_null_packet ( pulse_null_server& server, int32_t socket, const pulse_descriptor& head, const uint8_t* body );

	void pulse_null_command ( pulse_null_server& server, int32_t socket, const uint8_t* body, int32_t size );

	void pulse_null_send ( int32_t socket, const stock::list < uint8_t >& bytes );

	pulse_null_stream* pulse_null_find ( pulse_null_server& server, int32_t socket, uint32_t channel );

	void pulse_null_drop ( pulse_null_server& server, int32_t socket );

	void pulse_null_advance ( pulse_null_server& server, int64_t now );

	pulse_device_info pulse_null_device ( bool sink );

}

#endif