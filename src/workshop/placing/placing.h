#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

namespace workshop {

	void placing_register ( action_registry& registry );

	bool placing_place ( action_context& at, const action_values& given, action_result& out );

	bool placing_make ( action_context& at, const action_values& given, action_result& out );

	bool placing_rest ( action_context& at, const action_values& given, action_result& out );

	bool placing_at ( action_context& at, uint64_t id, const char* x, const char* y, const char* z );

}