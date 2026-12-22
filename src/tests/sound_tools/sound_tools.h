#pragma once

#include "tests/suite/suite.h"
#include "sound/sources/clip/clip.h"
#include "sound/mixing/mixer/mixer.h"

#define SOUND_TOOLS_CHANNELS_MOST 12

namespace tests {

	struct sound_take {

		float* planes [ SOUND_TOOLS_CHANNELS_MOST ] = { };
		int32_t channels = 0;
		int32_t frames = 0;

		sound_take ( int32_t channel_count, int32_t frame_count );

		~sound_take ( );

		sound_take ( const sound_take& ) = delete;

		sound_take& operator = ( const sound_take& ) = delete;

		float peak ( int32_t from, int32_t to ) const;

	};

	void sound_fill_tone ( sound::clip& into, int32_t rate, int32_t frames, double frequency, float amplitude );

	void sound_fill_ramp ( sound::clip& into, int32_t rate, int32_t frames );

	void sound_fill_level ( sound::clip& into, int32_t rate, int32_t frames, float level );

	float sound_ramp_value ( int64_t frame );

	sound::mixer_settings sound_plain_settings ( int32_t channels, int32_t rate );

	void sound_note ( const char* line );

}