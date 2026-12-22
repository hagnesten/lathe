#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "os/devices/sound_device/sound_device.h"
#include "sound/mixing/resampler/resampler.h"
#include "sound/speech/bands/bands.h"

#define MICROPHONE_ROOM 65536
#define MICROPHONE_LATE 24000
#define MICROPHONE_RATE_MOST 192000

namespace sound {

	struct microphone {

		os::sound_stream* stream = nullptr;
		int32_t sample_rate = 0;
		float ring [ MICROPHONE_ROOM ] = { };
		stock::atomic < int64_t > written;
		int64_t taken = 0;
		uint64_t part = 0;
		float around [ RESAMPLER_TAPS + SPEECH_HOP * 8 ] = { };

		microphone ( ) = default;

		microphone ( const microphone& ) = delete;

		microphone& operator = ( const microphone& ) = delete;

		~microphone ( );

	};

	bool microphone_open ( microphone& of );

	void microphone_close ( microphone& of );

	void microphone_take ( void* given, const float* frames, int32_t frame_count, int32_t channels );

	void microphone_skip ( microphone& of );

	bool microphone_frame ( microphone& of, float* out );

}