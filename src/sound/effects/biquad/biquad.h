#pragma once

#include "stock/essentials/integers/integers.h"

#define BIQUAD_CHANNELS_MOST 12
#define BIQUAD_FACTORS 5
#define BIQUAD_LOWEST 10.0
#define BIQUAD_Q_LEAST 0.05

namespace sound {

	enum class biquad_shape : int32_t {

		LOW_PASS,
		HIGH_PASS,
		BAND_PASS,
		PEAK,
		LOW_SHELF,
		HIGH_SHELF

	};

	struct biquad {

		double b0 = 1.0;
		double b1 = 0.0;
		double b2 = 0.0;
		double a1 = 0.0;
		double a2 = 0.0;
		double running [ BIQUAD_FACTORS ] = { 1.0, 0.0, 0.0, 0.0, 0.0 };
		bool fresh = true;
		double first [ BIQUAD_CHANNELS_MOST ] = { };
		double second [ BIQUAD_CHANNELS_MOST ] = { };

		void design ( biquad_shape shape, double frequency, double q, double decibels, int32_t sample_rate );

		void reset ( );

		void process ( float* const* planes, int32_t channels, int32_t frames );

		double response ( double frequency, int32_t sample_rate ) const;

	};

}