#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "sound/formats/vorbis/transform/transform.h"
#include "sound/speech/bands/bands.h"

#define TALKING_OVERLAP 256
#define TALKING_LEAST 24
#define TALKING_MOST 240
#define TALKING_ROUND 0.4f

namespace sound {

	struct talker {

		vorbis_transform plan;
		stock::list < float > slope;
		float before [ SPEECH_HOP ] = { };
		float block [ SPEECH_HOP * 2 ] = { };
		float spectrum [ SPEECH_HOP ] = { };

	};

	void talking_begin ( talker& of );

	void talking_frame ( talker& of, const float* samples, int32_t bytes_most, stock::list < uint8_t >& out );

	void talking_try ( const talker& of, const int32_t* levels, int32_t coarse, stock::list < uint8_t >& out );

	void talking_put ( stock::odds_writer& out, speech_odds& odds, int32_t band_class, int32_t near, int32_t value );

	float talking_loudness ( const float* samples );

}