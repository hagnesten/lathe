#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "sound/effects/shifter/shifter.h"

#define STRETCHES_NONE -1
#define STRETCHES_SPEED_LEAST 0.25f
#define STRETCHES_SPEED_MOST 4.0f

namespace sound {

	struct stretch {

		shifter unit;
		stock::atomic < int32_t > taken;

	};

	struct stretch_pool {

		stretch* slots = nullptr;
		int32_t count = 0;

		stretch_pool ( ) = default;

		~stretch_pool ( );

		stretch_pool ( const stretch_pool& ) = delete;

		stretch_pool& operator = ( const stretch_pool& ) = delete;

		void make ( int32_t wanted );

		void clear ( );

		int32_t take ( int32_t channels, int32_t sample_rate );

		void give ( int32_t slot );

	};

	double stretches_semitones ( float speed );

}