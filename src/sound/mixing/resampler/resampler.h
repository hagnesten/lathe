#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "sound/sources/clip/clip.h"

#define RESAMPLER_TAPS 32
#define RESAMPLER_BEFORE 15
#define RESAMPLER_AFTER 16
#define RESAMPLER_PHASE_BITS 8
#define RESAMPLER_PHASES 256
#define RESAMPLER_LEVELS 8
#define RESAMPLER_CUTOFF 0.90
#define RESAMPLER_KAISER_BETA 8.0
#define RESAMPLER_CUBIC_BEFORE 1
#define RESAMPLER_CUBIC_AFTER 2
#define RESAMPLER_FRAMES_MOST 0x20000000
#define RESAMPLER_UNIT 4294967296ull

namespace sound {

	enum class resample_quality : int32_t {

		SINC,
		CUBIC

	};

	struct resampler_bank {

		stock::atomic < int32_t > ready;
		stock::spin building;
		uint64_t steps [ RESAMPLER_LEVELS ] = { };
		float kernels [ RESAMPLER_LEVELS ] [ ( RESAMPLER_PHASES + 1 ) * RESAMPLER_TAPS ] = { };
		float slopes [ RESAMPLER_LEVELS ] [ RESAMPLER_PHASES * RESAMPLER_TAPS ] = { };

	};

	extern resampler_bank resampler_shared;

	double resampler_bessel ( double value );

	double resampler_tap ( double distance, double cutoff );

	void resampler_prepare ( );

	int32_t resampler_level ( uint64_t step );

	int32_t resampler_before ( resample_quality quality );

	int32_t resampler_after ( resample_quality quality );

	uint64_t resampler_step ( int32_t from_rate, int32_t to_rate, double pitch );

	void resample_sinc ( const float* const* inputs, float* const* outputs, int32_t channels, int32_t frames, uint64_t position, uint64_t step );

	void resample_cubic ( const float* const* inputs, float* const* outputs, int32_t channels, int32_t frames, uint64_t position, uint64_t step );

	void resample ( resample_quality quality, const float* const* inputs, float* const* outputs, int32_t channels, int32_t frames, uint64_t position, uint64_t step );

	bool resample_clip ( const clip& from, int32_t rate, clip& to );

}