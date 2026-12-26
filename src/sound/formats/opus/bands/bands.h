#pragma once

#include "stock/essentials/integers/integers.h"
#include "sound/formats/opus/ranging/ranging.h"
#include "sound/formats/opus/shares/shares.h"

#define OPUS_BAND_MOST 176
#define OPUS_FOLD_MOST 800
#define OPUS_PULSES_MOST 130
#define OPUS_FRAME_MOST 960
#define OPUS_BAND_LEAST 1.0e-15f

namespace sound {

	enum class opus_spread : uint8_t {

		NONE,
		LIGHT,
		NORMAL,
		HEAVY

	};

	struct opus_band_work {

		opus_range* from = nullptr;
		opus_spread spread = opus_spread::NORMAL;
		int32_t band = 0;
		int32_t shared = 0;
		int32_t left = 0;
		uint32_t seed = 0;
		float folded [ OPUS_BAND_MOST ] = { };
		float moved [ OPUS_BAND_MOST ] = { };

	};

	struct opus_band_angle {

		bool opposite = false;
		int32_t angle = 0;
		int32_t middle = 0;
		int32_t side = 0;
		int32_t lean = 0;
		int32_t used = 0;

	};

	uint32_t opus_band_seed ( uint32_t seed );

	void opus_band_level ( float* values, int32_t count, float gain );

	int32_t opus_band_cosine ( int32_t angle );

	int32_t opus_band_tangent ( int32_t side, int32_t middle );

	uint32_t opus_band_row ( int32_t count, int32_t pulses, uint32_t* row );

	void opus_band_pulses ( opus_range& from, int32_t count, int32_t pulses, int32_t* values );

	void opus_band_search ( const float* values, int32_t count, int32_t pulses, int32_t* out );

	void opus_band_turn ( float* values, int32_t count, int32_t step, float c, float s );

	void opus_band_smear ( float* values, int32_t count, int32_t blocks, int32_t pulses, opus_spread spread, bool back );

	void opus_band_pairs ( float* values, int32_t count, int32_t step );

	void opus_band_deal ( opus_band_work& of, float* values, int32_t count, int32_t blocks, bool ordered, bool back );

	int32_t opus_band_tilt ( const float* first, const float* second, int32_t count );

	opus_band_angle opus_band_meet ( opus_band_work& of, int32_t count, int32_t bits, int32_t scale, int32_t blocks, bool stereo, int32_t tilt );

	uint32_t opus_band_leaf ( opus_band_work& of, float* to, int32_t count, int32_t bits, int32_t blocks, const float* fold, int32_t scale, float gain, uint32_t filled );

	uint32_t opus_band_part ( opus_band_work& of, float* to, int32_t count, int32_t bits, int32_t blocks, const float* fold, int32_t scale, float gain, uint32_t filled );

	uint32_t opus_band_single ( opus_band_work& of, float* to, int32_t count, int32_t bits, int32_t blocks, int32_t change, const float* fold, int32_t scale, float* keep, float gain, uint32_t filled );

	int32_t opus_band_couple ( float* left, float* right, int32_t count, bool sides );

	uint32_t opus_band_both ( opus_band_work& of, float* mid, float* side, int32_t count, int32_t bits, int32_t blocks, int32_t change, const float* fold, int32_t scale, float* keep, uint32_t filled );

	void opus_band_merge ( float* mid, float* side, float weight, int32_t count );

	void opus_bands_read ( opus_range& from, const opus_shares& shares, float ( *to ) [ OPUS_FRAME_MOST ], int32_t channels, int32_t first, int32_t end, bool brief, opus_spread spread, const int32_t* changes, int32_t total, int32_t scale, uint32_t& seed, uint8_t ( *filled ) [ OPUS_BANDS ] );

}