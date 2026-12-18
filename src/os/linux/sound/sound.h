#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/linux/kernel/kernel.h"
#include "os/threading/threads/threads.h"
#include "os/devices/sound_device/sound_device.h"
#include "os/devices/sound_links/pulse_packets/pulse_packets.h"
#include "os/devices/sound_links/alsa_settings/alsa_settings.h"

#if defined ( __linux__ )

#define LINUX_CALL_EVENTFD2 290
#define LINUX_EVENT_CLOEXEC 0x80000
#define LINUX_EVENT_NONBLOCK 0x800
#define LINUX_EBADFD 77
#define LINUX_ESTRPIPE 86
#define LINUX_POLL_IN 0x1
#define LINUX_POLL_OUT 0x4
#define LINUX_POLL_ERROR 0x8
#define LINUX_POLL_HANG_UP 0x10
#define LINUX_SOUND_READY 0x1
#define LINUX_SOUND_WOKEN 0x2
#define LINUX_SOUND_IDLE 200000000ll
#define SOUND_STREAM_STOPPED 0
#define SOUND_STREAM_RUNNING 1
#define SOUND_STREAM_FAILED 2
#define SOUND_STREAM_PENDING 3
#define SOUND_LATENCY_EVERY 50000000ll
#define SOUND_USUAL_PERIOD_DIVISOR 100
#define SOUND_USUAL_PERIODS 4
#define SOUND_CHANNELS_MOST 8
#define SOUND_OPENED 1
#define SOUND_REFUSED 0
#define SOUND_NO_SERVER -1

namespace os {

	enum class sound_way : int32_t {

		PULSE,
		ALSA

	};

	struct pulse_packet {

		pulse_descriptor head;
		stock::list < uint8_t > body;

	};

	struct pulse_link {

		int32_t socket = -1;
		uint32_t version = 0;
		uint32_t next_tag = 1;
		bool broken = false;
		stock::list < uint8_t > in;
		int32_t in_at = 0;
		stock::list < pulse_packet > held;

	};

	struct sound_stream {

		sound_flow flow = sound_flow::OUTPUT;
		sound_way way = sound_way::PULSE;
		sound_fill fill = nullptr;
		sound_take take = nullptr;
		void* given = nullptr;
		int32_t channels = 0;
		int32_t sample_rate = 0;
		int32_t period_frames = 0;
		int32_t buffer_frames = 0;
		int32_t queue_frames = 0;
		int32_t frame_bytes = 0;
		int32_t piece_frames = 0;
		int64_t system_latency = 0;
		bool follows_preferred = false;
		pulse_link link;
		uint32_t channel = PULSE_INVALID;
		uint32_t device_index = PULSE_INVALID;
		stock::text device_name;
		stock::text preferred_name;
		int64_t credit = 0;
		uint32_t latency_tag = 0;
		uint32_t server_tag = 0;
		int64_t latency_asked = 0;
		stock::list < uint8_t > partial;
		int32_t pcm = -1;
		int32_t format = ALSA_FORMAT_FLOAT;
		bool prepared = false;
		float* frames = nullptr;
		uint8_t* converted = nullptr;
		int32_t wake = -1;
		thread worker;
		stock::atomic < int32_t > leaving;
		stock::atomic < int32_t > wanted;
		stock::atomic < int32_t > state;
		stock::atomic < uint32_t > notices;
		stock::atomic < int64_t > frames_done;
		stock::atomic < int64_t > calls_done;
		stock::atomic < int64_t > latency_sum;
		stock::atomic < int64_t > latency_count;
		stock::atomic < int64_t > latency_most;

	};

	void linux_sound_note ( sound_stream& stream, uint32_t bits );

	void linux_sound_measured ( sound_stream& stream, int64_t latency );

	void linux_sound_wake ( sound_stream& stream );

	void linux_sound_drain ( sound_stream& stream );

	int32_t linux_sound_wait ( int32_t file, int16_t wanted, int32_t wake, int64_t nanoseconds );

	bool linux_sound_buffers ( sound_stream& stream );

	sound_stream* linux_sound_open ( sound_flow flow, const char* device, int32_t period_frames, sound_fill fill, sound_take take, void* given );

	void linux_sound_thread ( void* given );

	void linux_sound_close ( sound_stream* stream );

}

#endif