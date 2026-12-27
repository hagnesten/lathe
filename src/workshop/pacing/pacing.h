#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

#define PACING_RATES 7
#define PACING_SCREEN ( -1 )
#define PACING_USUAL 60.0f
#define PACING_SHAPES 8

namespace workshop {

	void pacing_register ( action_registry& registry );

	bool pacing_stats ( action_context& at, const action_values& given, action_result& out );

	bool pacing_rate ( action_context& at, const action_values& given, action_result& out );

	int32_t pacing_rate_value ( int32_t index );

	int32_t pacing_rate_index ( int32_t fps );

	stock::text pacing_rate_name ( int32_t fps );

	stock::text pacing_rate_label ( int32_t fps );

	int32_t pacing_rate_drawn ( int32_t fps, float refresh );

	int64_t pacing_next ( int64_t paced, int64_t now, int32_t fps );

	bool pacing_shape ( action_context& at, const action_values& given, action_result& out );

	const char* pacing_shape_name ( int32_t index );

	const char* pacing_shape_title ( int32_t index );

	float pacing_shape_aspect ( int32_t index, const project* game, float width, float height );

}