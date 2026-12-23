#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "sound/mixing/mixer/mixer.h"
#include "sound/speech/line/line.h"

#define SPEAKERS_BUS "voice"
#define SPEAKERS_PRIORITY 32766
#define SPEAKERS_NEAR 2.0f
#define SPEAKERS_KEPT 10000000000ll
#define SPEAKERS_GLIDE 480

namespace play {

	struct speaker {

		int32_t slot = -1;
		sound::speech_line line;
		sound::voice_id voice;
		int64_t heard = 0;
		uint8_t away = 0;
		float gain = 1.0f;
		float pan = 0.0f;

	};

	struct speakers_state {

		stock::list < speaker* > lines;
		stock::list < int32_t > muted;

	};

	speaker* speakers_find ( const speakers_state& of, int32_t slot );

	void speakers_mute ( speakers_state& of, int32_t slot, bool on );

	void speakers_hear ( speakers_state& of, int32_t slot, uint32_t number, uint8_t away, const stock::list < uint8_t >& bytes, int32_t most, int64_t now );

	void speakers_play ( speakers_state& of, sound::mixer& mixer, int32_t bus, int64_t now );

	bool speakers_speaks ( const speakers_state& of, int32_t slot );

	void speakers_stop ( speakers_state& of );

}