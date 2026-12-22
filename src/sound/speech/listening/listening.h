#pragma once

#include "stock/essentials/integers/integers.h"
#include "sound/speech/talking/talking.h"

#define LISTENING_FADE 0.7f
#define LISTENING_MISSED_MOST 5

namespace sound {

	struct listener {

		vorbis_transform plan;
		stock::list < float > slope;
		float spectrum [ SPEECH_HOP ] = { };
		float block [ SPEECH_HOP * 2 ] = { };
		float tail [ SPEECH_HOP ] = { };
		uint32_t hiss = 1;
		int32_t missed = 0;

	};

	void listening_begin ( listener& of );

	void listening_frame ( listener& of, const uint8_t* bytes, int32_t size, float* out );

	void listening_miss ( listener& of, float* out );

	int32_t listening_take ( stock::odds_reader& in, speech_odds& odds, int32_t band_class, int32_t near );

	void listening_fill ( listener& of, int32_t band, float level, float step, bool coded );

	float listening_hiss ( listener& of );

	void listening_play ( listener& of, float* out );

}