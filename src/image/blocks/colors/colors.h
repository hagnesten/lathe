#pragma once

#include "stock/essentials/integers/integers.h"

namespace image {

	void bc1_colors ( const uint8_t* block, bool clear, uint16_t* rgba );

	void bc3_ramp ( const uint8_t* block, int32_t channel, uint16_t* rgba );

	void bc4_signed_ramp ( const uint8_t* block, int32_t channel, uint16_t* rgba );

	void bc2_alphas ( const uint8_t* block, uint16_t* rgba );

}