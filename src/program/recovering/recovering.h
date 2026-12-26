#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/device/device.h"

#define RECOVERING_AGAIN 1000
#define RECOVERING_SOON 10000000000ll
#define RECOVERING_MOST 3
#define RECOVERING_TRIES 40
#define RECOVERING_REST 250000000ll

namespace program {

	struct recovery_count {

		int64_t opened = 0;
		int32_t soon = 0;

	};

	gpu::device recovering_open ( const gpu::device_options& wanted, bool again, stock::text& why );

	void recovering_missing ( const stock::text& title, const stock::text& why, bool shown );

	bool recovering_goes_on ( recovery_count& count, int64_t now );

}