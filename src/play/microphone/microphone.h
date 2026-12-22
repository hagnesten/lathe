#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "sound/mixing/mixer/mixer.h"
#include "sound/sources/clip/clip.h"
#include "sound/sources/stream/stream.h"
#include "os/devices/sound_device/sound_device.h"
#include "sdk/lathe/lathe.h"

#define MICROPHONE_PERIOD 480
#define MICROPHONE_MARGIN 8192
#define MICROPHONE_CHANNELS_MOST 2
#define MICROPHONE_SECONDS_MOST 600.0f
#define MICROPHONE_LEVEL_SECONDS 0.05
#define MICROPHONE_LEAD_SECONDS 0.03f
#define MICROPHONE_BEND_MOST 0.005f
#define MICROPHONE_BEHIND_MOST 8
#define MICROPHONE_GLIDE 256

namespace play {

	struct microphone {

		os::sound_stream* stream = nullptr;
		bool open = false;
		int32_t channels = 0;
		int32_t sample_rate = 0;
		int32_t kept = 0;
		int32_t room = 0;
		stock::list < float > tape [ MICROPHONE_CHANNELS_MOST ];
		stock::atomic < int64_t > written;
		stock::atomic < uint32_t > energy;
		stock::atomic < uint32_t > peak;
		int64_t read_to = 0;
		sound::stream_source* live = nullptr;
		stock::list < sound::stream_source* > past;
		sound::voice_id heard;
		float behind = 0.0f;
		stock::list < sound::clip* > takes;
		stock::list < os::sound_device_facts > devices;

		microphone ( ) = default;

		microphone ( const microphone& ) = delete;

		microphone& operator = ( const microphone& ) = delete;

		~microphone ( );

	};

	bool microphone_open ( microphone& one, const char* device, float seconds, stock::text& why );

	bool microphone_ready ( microphone& one, int32_t channels, int32_t sample_rate, float seconds, stock::text& why );

	void microphone_close ( microphone& one, sound::mixer& mixer );

	void microphone_forget ( microphone& one );

	void microphone_take ( void* given, const float* frames, int32_t frame_count, int32_t channels );

	void microphone_measure ( microphone& one, const float* frames, int32_t frame_count, int32_t channels );

	lathe::microphone_facts microphone_look ( microphone& one );

	int32_t microphone_read ( microphone& one, float* into, int32_t room );

	bool microphone_hear ( microphone& one, sound::mixer& mixer, float volume, int32_t bus, stock::text& why );

	void microphone_quiet ( microphone& one, sound::mixer& mixer );

	void microphone_follow ( microphone& one, sound::mixer& mixer, double seconds );

	bool microphone_copy ( const microphone& one, sound::clip& out );

	bool microphone_play ( microphone& one, sound::mixer& mixer, float volume, int32_t bus, stock::text& why );

	bool microphone_save ( const microphone& one, const stock::text& path, stock::text& why );

	int32_t microphone_name ( microphone& one, int32_t index, char* into, int32_t room );

	void microphone_reclaim ( microphone& one );

}