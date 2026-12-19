#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define RECORDING_TICKS 120
#define RECORDING_EVERY 2
#define RECORDING_EVERY_MOST 60
#define RECORDING_TICKS_MOST 36000
#define RECORDING_RATE 60
#define RECORDING_TOLERANCE 8
#define RECORDING_TOLERANCE_MOST 96

namespace program {

	struct recording_plan {

		const char* path = nullptr;
		int32_t width = 0;
		int32_t height = 0;
		int32_t ticks = RECORDING_TICKS;
		int32_t every = RECORDING_EVERY;
		int32_t tolerance = RECORDING_TOLERANCE;
		bool reference = false;

	};

	int32_t recording_run ( workshop::shell& made, const recording_plan& plan );

}