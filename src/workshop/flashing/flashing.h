#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/writer/writer.h"
#include "image/flashes/flashes.h"
#include "image/stripes/stripes.h"
#include "workshop/actions/actions.h"

#define FLASHING_TICKS_MOST 36000
#define FLASHING_EVERY_MOST 10
#define FLASHING_WIDTH 384
#define FLASHING_HEIGHT 216

namespace workshop {

	struct striped_time {

		double from = 0.0;
		double to = 0.0;
		float share = 0.0f;

	};

	struct flashing_run {

		image::flash_watch watch;
		stock::list < striped_time > striped;
		bool stripes_open = false;

	};

	void flashing_register ( action_registry& registry );

	bool flashing_look ( flashing_run& run, const uint8_t* rgba, int32_t width, int32_t height, double time );

	const char* flashing_place ( const image::flash_found& one );

	stock::text flashing_lines ( const flashing_run& run );

	bool flashing_check ( action_context& at, const action_values& given, action_result& out );

}