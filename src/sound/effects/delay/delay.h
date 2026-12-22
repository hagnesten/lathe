#pragma once

#include "stock/essentials/integers/integers.h"

#define DELAY_CHANNELS_MOST 8
#define DELAY_SECONDS_MOST 2.0
#define DELAY_FEEDBACK_MOST 0.95

namespace sound {

	struct delay {

		float* memory = nullptr;
		float* lines [ DELAY_CHANNELS_MOST ] = { };
		int32_t room = 0;
		int32_t at = 0;
		int32_t channels = 0;
		int32_t sample_rate = 0;
		double length = 1.0;
		double wanted = 1.0;
		float feedback = 0.0f;
		float wet = 0.0f;
		float wet_before = 0.0f;
		bool fresh = true;

		delay ( ) = default;

		~delay ( );

		delay ( const delay& ) = delete;

		delay& operator = ( const delay& ) = delete;

		bool make ( int32_t channel_count, int32_t rate );

		void clear ( );

		void reset ( );

		void shape ( double seconds, double feedback_share, double mix );

		float tap ( int32_t channel, double behind ) const;

		void process ( float* const* planes, int32_t frames );

	};

}