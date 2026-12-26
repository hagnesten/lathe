#pragma once

#include "stock/essentials/integers/integers.h"
#include "sound/formats/opus/bands/bands.h"
#include "sound/formats/opus/music/music.h"

#define OPUS_JUDGE_SPAN ( OPUS_FRAME_MOST + OPUS_OVERLAP )
#define OPUS_JUDGE_CELL 40
#define OPUS_JUDGE_CELLS ( OPUS_JUDGE_SPAN / OPUS_JUDGE_CELL )
#define OPUS_JUDGE_FLOOR 1000.0f
#define OPUS_JUDGE_ATTACK 1.0f
#define OPUS_JUDGE_SCALE 3
#define OPUS_JUDGE_BEFORE 1026
#define OPUS_JUDGE_SLOW 256
#define OPUS_JUDGE_PERIOD_MOST 1022
#define OPUS_JUDGE_HEARD 1920
#define OPUS_JUDGE_BINS 801
#define OPUS_JUDGE_PARTS 64
#define OPUS_JUDGE_WIDE 0.5f
#define OPUS_JUDGE_QUIET_MOST 40.0f
#define OPUS_JUDGE_SAVED 0.5f
#define OPUS_JUDGE_COMB 0.4f
#define OPUS_JUDGE_ALIKE 0.6f
#define OPUS_JUDGE_SPARSE 0.7f
#define OPUS_JUDGE_FAINT 0.1f
#define OPUS_JUDGE_ANGLE 2.0f

namespace sound {

	struct opus_judge {

		opus_turning turning;
		stock::list < float > window;
		stock::list < uint8_t > parts;
		float starts [ OPUS_JUDGE_PARTS ] = { };
		float gains [ OPUS_JUDGE_PARTS ] = { };
		float quiet [ OPUS_JUDGE_PARTS ] = { };
		int32_t count = 0;

	};

	float opus_judge_bark ( float frequency );

	float opus_judge_quiet ( float frequency );

	void opus_judge_open ( opus_judge& to );

	float opus_judge_attack ( const float* values );

	float opus_judge_alike ( const float* values, int32_t count, int32_t period );

	opus_comb opus_judge_comb ( const float* values, const opus_comb& before );

	float opus_judge_length ( const float* values, int32_t count );

	float opus_judge_cost ( const float* values, int32_t count, int32_t change, bool brief );

	bool opus_judge_changes ( const float ( *bins ) [ OPUS_FRAME_MOST ], int32_t channels, int32_t end, bool brief, int32_t* changes );

	opus_spread opus_judge_spread ( const float ( *bins ) [ OPUS_FRAME_MOST ], int32_t channels, int32_t end );

	void opus_judge_masks ( opus_judge& of, const float* values, float* masks );

	void opus_judge_needs ( const opus_judge& of, const float* bins, const float* masks, int32_t end, float* needs );

	bool opus_judge_apart ( const float ( *bins ) [ OPUS_FRAME_MOST ], int32_t end );

}