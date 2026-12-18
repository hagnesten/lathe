#pragma once

#include "stock/essentials/integers/integers.h"

namespace stock {

	uint16_t half_from_float ( float value );

	float half_to_float ( uint16_t bits );

	uint32_t small_float_from_float ( float value, int32_t mantissa_bits );

	float small_float_to_float ( uint32_t bits, int32_t mantissa_bits );

}