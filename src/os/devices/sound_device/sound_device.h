#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define SOUND_NOTICE_PREFERRED_CHANGED 0x1u
#define SOUND_NOTICE_REMOVED 0x2u

namespace os {

	enum class sound_flow : int32_t {

		OUTPUT,
		INPUT

	};

	struct sound_device_facts {

		stock::text id;
		stock::text name;
		sound_flow flow = sound_flow::OUTPUT;
		bool preferred = false;
		bool loopback = false;
		int32_t channels = 0;
		int32_t sample_rate = 0;

	};

	struct sound_stream_facts {

		sound_flow flow = sound_flow::OUTPUT;
		int32_t channels = 0;
		int32_t sample_rate = 0;
		int32_t period_frames = 0;
		int32_t buffer_frames = 0;
		int32_t queue_frames = 0;
		int64_t reported_latency = 0;
		int64_t measured_latency = 0;
		int64_t most_latency = 0;
		int64_t frames_done = 0;
		int64_t calls_done = 0;
		bool running = false;

	};

	typedef void ( *sound_fill ) ( void* given, float* frames, int32_t frame_count, int32_t channels );

	typedef void ( *sound_take ) ( void* given, const float* frames, int32_t frame_count, int32_t channels );

	struct sound_stream;

	bool sound_devices ( sound_flow flow, stock::list < sound_device_facts >& found );

	sound_stream* sound_open_output ( const char* device, int32_t period_frames, sound_fill fill, void* given );

	sound_stream* sound_open_input ( const char* device, int32_t period_frames, sound_take take, void* given );

	bool sound_start ( sound_stream* stream );

	void sound_stop ( sound_stream* stream );

	void sound_close ( sound_stream* stream );

	sound_stream_facts sound_facts ( const sound_stream* stream );

	int64_t sound_latency ( const sound_stream* stream );

	uint32_t sound_notices ( sound_stream* stream );

	bool sound_null_start ( const stock::text& folder );

	void sound_null_stop ( );

	int64_t sound_null_heard ( );

	int64_t sound_null_loud ( );

	int64_t sound_null_recorded ( );

}