#pragma once

#include "stock/essentials/integers/integers.h"

#define LIMITER_CHANNELS_MOST 12
#define LIMITER_LOOKAHEAD_MOST 8192

namespace sound {

	struct limiter {

		int32_t channels = 0;
		int32_t lookahead = 0;
		float ceiling = 1.0f;
		float release = 0.0f;
		float* delay = nullptr;
		float* window_values = nullptr;
		int64_t* window_times = nullptr;
		float* box = nullptr;
		int32_t window_first = 0;
		int32_t window_count = 0;
		int32_t delay_at = 0;
		int32_t box_at = 0;
		double box_sum = 0.0;
		float held = 1.0f;
		float lowest = 1.0f;
		int64_t time = 0;

		limiter ( ) = default;

		~limiter ( );

		limiter ( const limiter& ) = delete;

		limiter& operator = ( const limiter& ) = delete;

		bool make ( int32_t channel_count, int32_t lookahead_frames, int32_t sample_rate, float ceiling_gain, float release_seconds );

		void clear ( );

		void reset ( );

		float wanted_gain ( float peak ) const;

		float follow ( float peak );

		void process ( float* const* planes, int32_t frames );

		int32_t latency ( ) const;

	};

}