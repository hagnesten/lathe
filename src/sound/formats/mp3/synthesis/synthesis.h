#pragma once

#include "stock/essentials/integers/integers.h"
#include "sound/formats/mp3/frames/frames.h"

#define MP3_BANDS 32
#define MP3_SLOTS 18
#define MP3_WINDOW 512
#define MP3_PAST 16

namespace sound {

	struct mp3_waves {

		float blocks [ 4 ] [ MP3_SLOTS ] [ MP3_SLOTS * 2 ] = { };
		float phases [ MP3_BANDS ] [ MP3_BANDS * 2 ] = { };
		float window [ MP3_WINDOW ] = { };

	};

	struct mp3_voice {

		float overlap [ MP3_BANDS ] [ MP3_SLOTS ] = { };
		float past [ MP3_PAST ] [ MP3_BANDS * 2 ] = { };
		int32_t slot = 0;

	};

	void mp3_waves_make ( mp3_waves& out );

	void mp3_synthesize ( const mp3_waves& waves, const mp3_part& part, const float* lines, int32_t used, mp3_voice& voice, float* out );

	void mp3_synthesize_slot ( const mp3_waves& waves, const float* bands, mp3_voice& voice, float* out );

}