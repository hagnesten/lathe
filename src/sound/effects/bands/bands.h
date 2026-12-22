#pragma once

#include "stock/essentials/integers/integers.h"

#define BANDS_COUNT 3
#define BANDS_CHANNELS_MOST 16
#define BANDS_LOW_EDGE 500.0
#define BANDS_HIGH_EDGE 4000.0

namespace sound {

	struct band_levels {

		float of [ BANDS_COUNT ] = { 1.0f, 1.0f, 1.0f };

		bool flat ( ) const;

		bool same ( const band_levels& other ) const;

		float most ( ) const;

	};

	struct band_answer {

		double real [ BANDS_COUNT ] = { };
		double turned [ BANDS_COUNT ] = { };

		double gain ( const float* levels ) const;

	};

	double bands_share ( double edge, int32_t sample_rate );

	double bands_middle ( int32_t band );

	band_answer bands_answer ( double frequency, int32_t sample_rate );

	struct bands {

		band_levels now;
		band_levels wanted;
		int32_t left = 0;
		double low [ BANDS_CHANNELS_MOST ] = { };
		double lower [ BANDS_CHANNELS_MOST ] = { };

		void set ( const band_levels& levels, int32_t glide_frames );

		void process ( float* const* planes, int32_t channels, int32_t frames, int32_t sample_rate );

		void skip ( );

	};

}