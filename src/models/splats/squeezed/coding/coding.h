#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define SQUEEZED_SHORT 0x01000000u
#define SQUEEZED_BITS 15
#define SQUEEZED_BIT_BITS 13
#define SQUEEZED_BIT_CYCLE 64
#define SQUEEZED_PLAIN_MOST 16
#define SQUEEZED_TAIL_BITS 8
#define SQUEEZED_RECENT 5

namespace models {

	struct squeezed_model {

		stock::list < uint16_t > counts;
		stock::list < uint16_t > starts;
		stock::list < uint16_t > table;
		uint32_t total = 0;
		uint32_t cycle = 0;
		uint32_t left = 0;
		int32_t symbols = 0;
		int32_t shift = 0;

		void make ( int32_t amount );

		void settle ( );

	};

	struct squeezed_bit {

		uint32_t zeros = 1;
		uint32_t total = 2;
		uint32_t chance = 1u << ( SQUEEZED_BIT_BITS - 1 );
		uint32_t left = 4;
		uint32_t cycle = 4;

		void settle ( );

	};

	struct squeezed_stream {

		const uint8_t* at = nullptr;
		const uint8_t* end = nullptr;
		uint32_t value = 0;
		uint32_t span = 0xFFFFFFFFu;
		bool cut = false;

		void start ( const uint8_t* from, const uint8_t* to );

		void refill ( );

		bool flip ( squeezed_bit& by );

		int32_t symbol ( squeezed_model& by, int32_t symbols );

		uint32_t bits ( int32_t amount );

	};

	struct squeezed_number {

		stock::list < squeezed_model > sizes;
		stock::list < squeezed_model > tails;
		squeezed_bit even;
		int32_t bits = 32;
		int32_t size = 0;

		void start ( int32_t wide, int32_t contexts );

		int32_t next ( squeezed_stream& from, int32_t guess, int32_t context );

	};

	struct squeezed_recent {

		int32_t values [ SQUEEZED_RECENT ] = { };
		bool high = true;

		void add ( int32_t value );

		int32_t middle ( ) const;

	};

	int32_t squeezed_moved ( int32_t value, int32_t by );

}