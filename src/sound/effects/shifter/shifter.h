#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "sound/spectrum/fourier/fourier.h"

#define SHIFTER_CHANNELS_MOST 16
#define SHIFTER_OVERLAP 4
#define SHIFTER_SCALE ( 1.0f / ( 0.375f * SHIFTER_OVERLAP ) )
#define SHIFTER_SEMITONES_MOST 24.0
#define SHIFTER_FLOOR 1e-12f

namespace sound {

	struct shifter {

		fourier plan;
		int32_t channels = 0;
		int32_t hop = 0;
		int32_t at = 0;
		double ratio = 1.0;
		stock::list < float > window;
		stock::list < float > heard [ SHIFTER_CHANNELS_MOST ];
		stock::list < float > made [ SHIFTER_CHANNELS_MOST ];
		stock::list < float > real [ SHIFTER_CHANNELS_MOST ];
		stock::list < float > imaginary [ SHIFTER_CHANNELS_MOST ];
		stock::list < float > real_before [ SHIFTER_CHANNELS_MOST ];
		stock::list < float > imaginary_before [ SHIFTER_CHANNELS_MOST ];
		stock::list < float > block;
		stock::list < float > moved_real;
		stock::list < float > moved_imaginary;
		stock::list < float > power;
		stock::list < double > turned;
		stock::list < double > turned_before;
		stock::list < int32_t > shifts;
		stock::list < double > boosts;

		bool make ( int32_t channel_count, int32_t sample_rate );

		void reset ( );

		void shape ( double semitones );

		int32_t latency ( ) const;

		void process ( float* const* planes, int32_t frames );

		void frame ( );

		double true_bin ( int32_t peak ) const;

		void plan_shifts ( );

		void move_bins ( int32_t channel );

	};

	double shifter_kept ( double bins_off );

}