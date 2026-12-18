#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

#define PACING_WINDOW 0.5
#define PACING_RATES 6

namespace workshop {

	struct frame_stats {

		double window_start = -1.0;
		int32_t frames = 0;
		double spent = 0.0;
		double longest = 0.0;
		float fps = 0.0f;
		float ms = 0.0f;
		float worst_ms = 0.0f;

	};

	void pacing_register ( action_registry& registry );

	bool pacing_stats ( action_context& at, const action_values& given, action_result& out );

	bool pacing_rate ( action_context& at, const action_values& given, action_result& out );

	int32_t pacing_rate_value ( int32_t index );

	int32_t pacing_rate_index ( int32_t fps );

	stock::text pacing_rate_name ( int32_t fps );

	void pacing_count ( frame_stats& stats, double now, double frame_seconds );

	int64_t pacing_next ( int64_t paced, int64_t now, int32_t fps );

}