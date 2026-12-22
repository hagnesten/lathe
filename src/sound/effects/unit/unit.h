#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "sound/effects/catalog/catalog.h"
#include "sound/effects/biquad/biquad.h"
#include "sound/effects/compressor/compressor.h"
#include "sound/effects/reverb/reverb.h"
#include "sound/effects/delay/delay.h"
#include "sound/effects/chorus/chorus.h"
#include "sound/effects/distortion/distortion.h"
#include "sound/effects/shifter/shifter.h"
#include "sound/effects/convolver/convolver.h"
#include "sound/blocks/block/block.h"

#define UNIT_ENABLED CATALOG_VALUES_MOST
#define UNIT_CHUNK 64
#define UNIT_SOUND_SPEED 343.2

namespace sound {

	struct effect_unit {

		effect_kind kind = effect_kind::NONE;
		int32_t channels = 0;
		int32_t sample_rate = 0;
		float values [ CATALOG_VALUES_MOST ] = { };
		float targets [ CATALOG_VALUES_MOST ] = { };
		float steps [ CATALOG_VALUES_MOST ] = { };
		int32_t left [ CATALOG_VALUES_MOST ] = { };
		bool stale = true;
		float presence = 1.0f;
		float presence_wanted = 1.0f;
		float presence_step = 0.0f;
		int32_t presence_left = 0;
		biquad filter;
		compressor squeeze;
		reverb room;
		delay echo;
		chorus crowd;
		distortion grit;
		shifter pitch;
		convolver place;
		block_unit code;
		stock::atomic < uint32_t > reduction_shown;

		effect_unit ( ) = default;

		effect_unit ( const effect_unit& ) = delete;

		effect_unit& operator = ( const effect_unit& ) = delete;

	};

	bool unit_make ( effect_unit& unit, effect_kind kind, int32_t channels, int32_t sample_rate );

	void unit_set ( effect_unit& unit, int32_t which, float value, int32_t glide_frames );

	void unit_enable ( effect_unit& unit, bool enabled, int32_t glide_frames );

	void unit_advance ( effect_unit& unit, int32_t frames );

	void unit_apply ( effect_unit& unit );

	void unit_run ( effect_unit& unit, float* const* planes, const float* const* key, int32_t frames );

	void unit_work ( effect_unit& unit, float* const* planes, const float* const* key, int32_t frames );

	void unit_run_code ( effect_unit& unit, float* const* planes, int32_t frames );

	void unit_blend ( effect_unit& unit, float* const* planes, const float* const* key, int32_t frames );

	void unit_rest ( effect_unit& unit );

	bool unit_heard ( const effect_unit& unit );

	float unit_reduction ( const effect_unit& unit );

	biquad_shape unit_shape ( effect_kind kind );

}