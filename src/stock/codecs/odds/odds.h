#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define ODDS_ONE 4096
#define ODDS_ADAPT 4

namespace stock {

	struct odds_writer {

		list < uint8_t > bytes;
		uint64_t low = 0;
		uint32_t range = 0xFFFFFFFFu;

		void bit ( uint16_t& zero, bool value );

		void plain ( uint32_t value, int32_t count );

		void finish ( );

		void settle ( );

	};

	struct odds_reader {

		const uint8_t* bytes = nullptr;
		int32_t size = 0;
		int32_t at = 0;
		uint32_t code = 0;
		uint32_t range = 0xFFFFFFFFu;

		odds_reader ( const uint8_t* from, int32_t count );

		bool bit ( uint16_t& zero );

		uint32_t plain ( int32_t count );

		void settle ( );

	};

	void odds_learn ( uint16_t& zero, bool value );

}