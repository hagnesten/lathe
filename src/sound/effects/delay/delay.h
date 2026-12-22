#pragma once

#include "stock/essentials/integers/integers.h"
#include "sound/effects/line/line.h"

#define DELAY_SECONDS_MOST 2.0
#define DELAY_FEEDBACK_MOST 0.95

namespace sound {

	struct delay {

		delay_line line;
		int32_t sample_rate = 0;
		double length = 1.0;
		double wanted = 1.0;
		float feedback = 0.0f;
		float wet = 0.0f;
		float wet_before = 0.0f;
		bool fresh = true;

		bool make ( int32_t channel_count, int32_t rate );

		void reset ( );

		void shape ( double seconds, double feedback_share, double mix );

		void process ( float* const* planes, int32_t frames );

	};

}