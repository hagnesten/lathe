#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "image/exr/reading/reading.h"

#define PIZ_SYMBOLS 65537
#define PIZ_BITMAP 8192
#define PIZ_HEAD 20
#define PIZ_LENGTH_MOST 58
#define PIZ_SHORT_RUN 59
#define PIZ_LONG_RUN 63
#define PIZ_FAST_BITS 13

namespace image {

	struct piz_bits {

		const uint8_t* at = nullptr;
		const uint8_t* end = nullptr;
		uint64_t held = 0;
		int32_t count = 0;

		bool need ( int32_t amount );

		uint32_t take ( int32_t amount );

	};

	struct piz_code {

		stock::list < uint8_t > lengths;
		stock::list < int32_t > sorted;
		stock::list < uint32_t > fast;
		uint64_t firsts [ PIZ_LENGTH_MOST + 1 ] = { };
		int32_t counts [ PIZ_LENGTH_MOST + 1 ] = { };
		int32_t starts [ PIZ_LENGTH_MOST + 1 ] = { };
		int32_t longest = 0;

	};

	bool piz_unpack ( const exr_part& part, const exr_box& box, const uint8_t* from, int32_t size, stock::list < uint8_t >& planes );

	bool piz_symbols ( const uint8_t* from, int32_t size, stock::list < uint16_t >& out );

	bool piz_code_read ( piz_bits& bits, int32_t first, int32_t last, piz_code& code );

	bool piz_code_make ( piz_code& code );

	bool piz_symbol ( piz_bits& bits, const piz_code& code, int32_t& symbol );

	void piz_waves ( uint16_t* values, int32_t wide, int32_t across, int32_t high, int32_t down, int32_t most );

	void piz_pair ( uint16_t& low, uint16_t& high, bool small );

}