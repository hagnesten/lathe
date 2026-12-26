#pragma once

#include "stock/essentials/integers/integers.h"
#include "sound/formats/opus/judging/judging.h"
#include "sound/formats/opus/music/music.h"

#define OPUS_MAKING_SKIP 120
#define OPUS_MAKING_FLOOR -9.0f
#define OPUS_MAKING_LOUDEST 2.0f
#define OPUS_MAKING_QUIET 0.25f
#define OPUS_MAKING_TURNS 3
#define OPUS_MAKING_LEVEL 0.35f
#define OPUS_MAKING_RISE 57000.0f
#define OPUS_MAKING_HEAD 60.0f
#define OPUS_MAKING_MOST 2.0f
#define OPUS_MAKING_LEAST 16
#define OPUS_MAKING_BOOST 0.6f
#define OPUS_MAKING_BEND 0.4f
#define OPUS_MAKING_LOW 0.35f

namespace sound {

	struct opus_choices {

		bool fresh = false;
		bool silent = false;
		bool brief = false;
		bool second = false;
		bool apart = false;
		opus_spread spread = opus_spread::NORMAL;
		opus_comb comb;
		int32_t trim = 5;
		int32_t shared = OPUS_BANDS;
		int32_t changes [ OPUS_BANDS ] = { };
		int32_t boosts [ OPUS_BANDS ] = { };
		float needs [ OPUS_BANDS ] = { };

	};

	struct opus_maker {

		const float* planes [ 2 ] = { };
		int64_t frames = 0;
		int32_t channels = 0;
		int32_t kept = 0;
		bool brief = false;
		opus_comb comb;
		opus_music music;
		opus_choices plan;
		float bins [ 2 ] [ OPUS_FRAME_MOST ] = { };
		float wanted [ 2 ] [ OPUS_BANDS ] = { };

	};

	void opus_maker_open ( opus_maker& to, const float* first, const float* second, int64_t frames, int32_t end );

	float opus_maker_sample ( const opus_maker& of, int32_t channel, int64_t at );

	void opus_maker_look ( opus_maker& of, opus_music_plans& plans, opus_judge& judge, int64_t index, int32_t bits, bool fresh );

	void opus_maker_levels ( opus_maker& of, opus_range& to );

	int32_t opus_maker_size ( const opus_maker& of, int32_t rate );

	void opus_maker_share ( const opus_maker& of, int32_t trim, int32_t total, opus_shares& shares );

	void opus_maker_boost ( opus_maker& of, int32_t total );

	void opus_maker_put ( opus_maker& of, uint8_t* bytes, int32_t size );

}