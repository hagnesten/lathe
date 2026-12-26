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

	void opus_music_coarse ( opus_music& of, opus_range& from, bool alone, int32_t scale );

	void opus_music_fine ( opus_music& of, opus_range& from, const opus_shares& shares );

	void opus_music_late ( opus_music& of, opus_range& from, const opus_shares& shares, int32_t left );

	void opus_music_changes ( const opus_music& of, opus_range& from, bool brief, int32_t scale, int32_t* changes );

	void opus_music_fill ( const opus_music& of, float ( *values ) [ OPUS_FRAME_MOST ], const uint8_t ( *filled ) [ OPUS_BANDS ], const opus_shares& shares, int32_t scale, uint32_t seed );

	void opus_music_comb ( const opus_music_plans& plans, float* values, int32_t count, const opus_comb& from, const opus_comb& to );

	void opus_music_sound ( opus_music& of, opus_music_plans& plans, float ( *values ) [ OPUS_FRAME_MOST ], int32_t scale, bool brief, bool silent, const opus_comb& comb, float* const* out );

	void opus_music_guess ( opus_music& of, opus_music_plans& plans, int32_t scale, float* const* out );

	void opus_music_read ( opus_music& of, opus_music_plans& plans, opus_range* from, int32_t length, int32_t scale, float* const* out );

}