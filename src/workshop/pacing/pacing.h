#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

#define PACING_RATES 6

namespace workshop {

	void pacing_register ( action_registry& registry );

	bool pacing_stats ( action_context& at, const action_values& given, action_result& out );

	bool pacing_rate ( action_context& at, const action_values& given, action_result& out );

	int32_t pacing_rate_value ( int32_t index );

	int32_t pacing_rate_index ( int32_t fps );

	stock::text pacing_rate_name ( int32_t fps );

	int64_t pacing_next ( int64_t paced, int64_t now, int32_t fps );

}