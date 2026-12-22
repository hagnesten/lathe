#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define RANS_SCALE_BITS 12
#define RANS_SCALE 4096
#define RANS_LOW 8388608u
#define RANS_SYMBOLS_MOST 256

namespace stock {

	struct rans_slot {

		uint16_t freq = 0;
		uint16_t within = 0;
		uint8_t symbol = 0;

	};

	void rans_normalize ( const uint32_t* counts, int32_t symbols, uint16_t* freqs );

	void rans_encode ( const uint8_t* symbols, int32_t count, list < uint8_t >& out );

	bool rans_decode ( const uint8_t*& at, const uint8_t* end, uint8_t* symbols, int32_t count, rans_slot* slots );

}