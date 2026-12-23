#pragma once

#include "workshop/actions/actions.h"

#define FRONTING_LAYER_MOST 1000000

namespace workshop {

	void fronting_register ( action_registry& registry );

	bool fronting_raise ( action_context& at, const action_values& given, action_result& out );

	bool fronting_lower ( action_context& at, const action_values& given, action_result& out );

	bool fronting_move ( action_context& at, const action_values& given, int32_t by, action_result& out );

}