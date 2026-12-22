#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define COINS_COSTS 256

namespace video {

	struct coin_writer {

		stock::list < uint8_t > bytes;
		uint64_t bottom = 0;
		uint32_t range = 255;
		int32_t held = 0;

		void put ( bool set, int32_t odds );

		void number ( uint32_t value, int32_t count );

		void pass ( int32_t count );

		void finish ( );

	};

	struct coin_costs {

		int32_t of [ COINS_COSTS ] = { };

		void begin ( );

		int32_t put ( bool set, int32_t odds ) const;

	};

	uint8_t coins_odds ( int64_t clear, int64_t set );

}