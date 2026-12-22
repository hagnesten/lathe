#pragma once

#include "stock/essentials/integers/integers.h"

namespace image {

	uint16_t etc_limit ( int32_t value );

	int32_t etc_widen ( int32_t value, int32_t bits );

	void etc_planar ( const uint8_t* block, uint16_t* rgba );

	void etc_four_colors ( const uint8_t* block, bool second, bool solid, uint16_t* rgba );

	void etc_colors ( const uint8_t* block, bool holes, uint16_t* rgba );

	int32_t etc_ramp ( uint32_t table, uint32_t pick );

	void etc_alphas ( const uint8_t* block, uint16_t* rgba );

	void etc_eleven_bits ( const uint8_t* block, int32_t channel, bool negatives, uint16_t* rgba );

}