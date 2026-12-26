#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "sound/formats/opus/bands/bands.h"
#include "sound/formats/opus/ranging/ranging.h"
#include "sound/formats/opus/shares/shares.h"
#include "sound/formats/opus/turning/turning.h"

#define OPUS_MUSIC_PAST 1088
#define OPUS_MUSIC_LEAST 15
#define OPUS_MUSIC_QUIET -28.0f
#define OPUS_MUSIC_LOUDEST 32.0f
#define OPUS_MUSIC_GAIN 0.09375f
#define OPUS_MUSIC_EMPHASIS 0.85000610f

namespace sound {

	struct opus_comb {

		int32_t period = OPUS_MUSIC_LEAST;
		float gain = 0.0f;
		int32_t shape = 0;

	};

	struct opus_music {

		int32_t outs = 0;
		int32_t channels = 0;
		int32_t first = 0;
		int32_t end = 0;
		uint32_t seed = 0;
		int32_t lost = 0;
		float levels [ 2 ] [ OPUS_BANDS ] = { };
		float before [ 2 ] [ OPUS_BANDS ] = { };
		float earlier [ 2 ] [ OPUS_BANDS ] = { };
		float past [ 2 ] [ OPUS_MUSIC_PAST + OPUS_FRAME_MOST ] = { };
		float tails [ 2 ] [ OPUS_OVERLAP ] = { };
		float dulls [ 2 ] = { };
		opus_comb comb;
		opus_comb last_comb;

	};

	struct opus_music_plans {

		opus_turning turnings [ 4 ];
		stock::list < float > slope;

	};

	void opus_music_open ( opus_music_plans& to );

	void opus_music_forget ( opus_music& of );

	float opus_music_mean ( int32_t band );

	const int8_t* opus_music_row ( int32_t scale, bool brief );

	void opus_music_coarse ( opus_music& of, opus_range& from, bool alone, int32_t scale, const float ( *wanted ) [ OPUS_BANDS ] = nullptr );

	void opus_music_fine ( opus_music& of, opus_range& from, const opus_shares& shares, const float ( *wanted ) [ OPUS_BANDS ] = nullptr );

	void opus_music_late ( opus_music& of, opus_range& from, const opus_shares& shares, int32_t left, const float ( *wanted ) [ OPUS_BANDS ] = nullptr );

	void opus_music_changes ( const opus_music& of, opus_range& from, bool brief, int32_t scale, int32_t* changes, bool second = false );

	void opus_music_tune ( opus_range& from, opus_comb& comb );

	opus_spread opus_music_spread ( opus_range& from, opus_spread wanted = opus_spread::NORMAL );

	int32_t opus_music_trim ( const opus_music& of, opus_range& from, opus_shares& shares, int32_t scale, const int32_t* boosts = nullptr, int32_t trim = 5 );

	void opus_music_fill ( const opus_music& of, float ( *values ) [ OPUS_FRAME_MOST ], const uint8_t ( *filled ) [ OPUS_BANDS ], const opus_shares& shares, int32_t scale, uint32_t seed );

	void opus_music_comb ( const opus_music_plans& plans, float* values, const float* past, int32_t count, const opus_comb& from, const opus_comb& to, float sign );

	void opus_music_sound ( opus_music& of, opus_music_plans& plans, float ( *values ) [ OPUS_FRAME_MOST ], int32_t scale, bool brief, bool silent, const opus_comb& comb, float* const* out );

	void opus_music_guess ( opus_music& of, opus_music_plans& plans, int32_t scale, float* const* out );

	void opus_music_read ( opus_music& of, opus_music_plans& plans, opus_range* from, int32_t length, int32_t scale, float* const* out );

}