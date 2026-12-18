#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/numbers/random/random.h"
#include "sound/sources/clip/clip.h"
#include "sound/mixing/mixer/mixer.h"
#include "os/devices/sound_device/sound_device.h"
#include "samples/ember/arena/arena.h"

#define SOUNDS_RATE 48000
#define SOUNDS_HUM_SECONDS 8
#define SOUNDS_PEAK 0.8f

namespace ember {

	struct sound_bank {

		sound::clip spark;
		sound::clip hit;
		sound::clip dash;
		sound::clip level;
		sound::clip over;
		sound::clip hum;

	};

	struct speaker {

		os::sound_stream* stream = nullptr;
		sound::mixer mixer;
		sound::voice_id hum;
		bool open = false;

	};

	bool sounds_make ( sound_bank& bank );

	void sounds_tone ( float* into, int32_t frames, double start, double frequency, double length, double decay, float level );

	void sounds_glide ( float* into, int32_t frames, double from, double to, double length, double decay, float level );

	void sounds_noise ( float* into, int32_t frames, stock::random_state& random, double length, double attack, double decay, float smooth_from, float smooth_to, float level );

	void sounds_hum ( float* into, int32_t frames );

	void sounds_peak ( float* into, int32_t frames, float peak );

	bool speaker_open ( speaker& out );

	void speaker_close ( speaker& out );

	void speaker_fill ( void* given, float* frames, int32_t frame_count, int32_t channels );

	void speaker_hum ( speaker& out, const sound_bank& bank, float volume );

	void speaker_events ( speaker& out, const sound_bank& bank, const arena& state );

}