#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"

#define CLIP_CHANNELS_MOST 64

namespace sound {

	struct clip {

		float* samples = nullptr;
		int32_t channels = 0;
		int32_t sample_rate = 0;
		int32_t frames = 0;
		int32_t loop_start = 0;
		int32_t loop_end = 0;
		mutable stock::atomic < int32_t > users;

		clip ( ) = default;

		clip ( clip&& other );

		~clip ( );

		clip ( const clip& ) = delete;

		clip& operator = ( const clip& ) = delete;

		clip& operator = ( clip&& other );

		bool make ( int32_t channel_count, int32_t rate, int32_t frame_count );

		void clear ( );

		float* plane ( int32_t channel );

		const float* plane ( int32_t channel ) const;

		bool has_loop ( ) const;

		bool set_loop ( int32_t start, int32_t end );

		void clear_loop ( );

		bool in_use ( ) const;

		double seconds ( ) const;

	};

}