#pragma once

#include "stock/essentials/integers/integers.h"

#define WAVES_LEVEL_MOST 2047

namespace video {

	void waves_forward ( const uint8_t* wanted, int32_t wanted_stride, const uint8_t* guessed, int32_t guessed_stride, int16_t* out );

	void waves_gather ( const int16_t* blocks, int16_t* means );

	bool waves_levels ( const int16_t* values, int32_t first, const int32_t* steps, float round, int16_t* out );

	void waves_values ( const int16_t* levels, const int32_t* steps, int16_t* out );

}