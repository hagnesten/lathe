#pragma once

#include "stock/essentials/integers/integers.h"

#define LEVELS_SILENT_DECIBELS -1000.0f

namespace sound {

	float decibels_to_gain ( float decibels );

	float gain_to_decibels ( float gain );

	void pan_gains ( float pan, float& left, float& right );

	void default_matrix ( int32_t in_channels, int32_t out_channels, float pan, float* gains );

}