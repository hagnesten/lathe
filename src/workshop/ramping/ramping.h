#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "world/ramps/ramps.h"

#define RAMPING_SEEN 8

namespace workshop {

	struct ramp_seen {

		world::ramp shown;
		int32_t selected = -1;
		float edge [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
		float mark [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };

	};

	struct ramp_editing {

		stock::text key;
		int32_t selected = -1;
		int32_t dragging = -1;
		bool moved = false;
		ramp_seen seen [ RAMPING_SEEN ];
		int32_t seen_count = 0;

	};

	stock::text ramping_values ( const world::ramp& from );

	void ramping_start ( world::ramp& into );

	int32_t ramping_add ( world::ramp& into, float at );

	void ramping_remove ( world::ramp& into, int32_t index );

	int32_t ramping_nearest ( const world::ramp& from, float at, float reach );

}