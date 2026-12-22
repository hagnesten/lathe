#pragma once

#include "stock/essentials/integers/integers.h"

#define LEVELS_SILENT_DECIBELS -1000.0f
#define LEVELS_NEPERS_IN_DECIBEL 0.11512925464970228420
#define LEVELS_DECIBELS_IN_NEPER 8.68588963806503655302

namespace sound {

	float decibels_to_gain ( float decibels );

	float gain_to_decibels ( float gain );

	void pan_gains ( float pan, float& left, float& right );

	void default_matrix ( int32_t in_channels, int32_t out_channels, float pan, float* gains );

}