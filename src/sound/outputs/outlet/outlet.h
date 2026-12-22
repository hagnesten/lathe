#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "sound/mixing/mixer/mixer.h"
#include "sound/outputs/speakers/speakers.h"

#define OUTLET_FRAMES 256
#define OUTLET_ROOM 4096
#define OUTLET_CHANNELS_MOST 32

namespace sound {

	struct outlet {

		mixer* from = nullptr;
		int32_t channels = 0;
		int32_t sample_rate = 0;
		bool plain = false;
		bool folds = false;
		uint64_t step = RESAMPLER_UNIT;
		uint64_t cursor = 0;
		int32_t held = 0;
		stock::list < float > matrix;
		stock::list < float > mixed;
		stock::list < float > bent;
		stock::list < float > folded;
		limiter guard;

		outlet ( ) = default;

		outlet ( const outlet& ) = delete;

		outlet& operator = ( const outlet& ) = delete;

		bool make ( mixer& mixing, int32_t channel_count, int32_t rate );

		void fill ( float* frames, int32_t count );

		void bend ( float* const* into, int32_t frames );

	};

}