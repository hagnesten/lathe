#pragma once

#include "stock/essentials/integers/integers.h"

#define LINE_CHANNELS_MOST 12

namespace sound {

	struct delay_line {

		float* memory = nullptr;
		float* lanes [ LINE_CHANNELS_MOST ] = { };
		int32_t room = 0;
		int32_t at = 0;
		int32_t channels = 0;

		delay_line ( ) = default;

		~delay_line ( );

		delay_line ( const delay_line& ) = delete;

		delay_line& operator = ( const delay_line& ) = delete;

		bool make ( int32_t channel_count, int32_t frames );

		void clear ( );

		void reset ( );

		void write ( int32_t channel, float value );

		void step ( );

		float tap ( int32_t channel, double behind ) const;

		float tap_smooth ( int32_t channel, double behind ) const;

	};

}