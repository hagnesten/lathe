#pragma once

#include "stock/essentials/integers/integers.h"

#define COMPRESSOR_SETTLED -0.0001

namespace sound {

	struct compressor {

		double threshold = -18.0;
		double ratio = 4.0;
		double knee = 6.0;
		double makeup = 0.0;
		double makeup_before = 0.0;
		bool fresh = true;
		double attack_keep = 0.0;
		double release_keep = 0.0;
		double quiet = 0.0;
		double reduction = 0.0;
		double deepest = 0.0;

		void shape ( double threshold_decibels, double ratio_wanted, double knee_decibels, double makeup_decibels, double attack_seconds, double release_seconds, int32_t sample_rate );

		void reset ( );

		double curve ( double level ) const;

		void process ( float* const* planes, const float* const* key, int32_t channels, int32_t frames );

	};

	double compressor_keep ( double seconds, int32_t sample_rate );

}