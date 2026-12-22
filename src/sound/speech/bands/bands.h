#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/codecs/odds/odds.h"

#define SPEECH_RATE 24000
#define SPEECH_HOP 512
#define SPEECH_BANDS 25
#define SPEECH_LEVELS 64
#define SPEECH_LEVEL_ZERO 44
#define SPEECH_COARSE_MOST 63
#define SPEECH_CLASSES 12
#define SPEECH_NEAR 3
#define SPEECH_LEAPS 8
#define SPEECH_STEPS 14
#define SPEECH_PEAK 32767

namespace sound {

	struct speech_odds {

		uint16_t level_moved [ SPEECH_NEAR ];
		uint16_t level_up [ SPEECH_NEAR ];
		uint16_t level_more [ SPEECH_LEAPS ];
		uint16_t zero [ SPEECH_CLASSES ] [ SPEECH_NEAR ];
		uint16_t more [ SPEECH_CLASSES ];

		speech_odds ( );

	};

	extern const int16_t speech_edges [ SPEECH_BANDS + 1 ];

	void bands_levels ( const float* spectrum, int32_t* levels );

	void bands_put ( stock::odds_writer& out, speech_odds& odds, const int32_t* levels );

	void bands_take ( stock::odds_reader& in, speech_odds& odds, int32_t* levels );

	int32_t bands_step ( const int32_t* levels, int32_t band, int32_t coarse );

	int32_t bands_class ( int32_t level, int32_t step );

	float bands_level_size ( int32_t level );

	float bands_step_size ( int32_t step );

}