#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

namespace workshop {

	void building_register ( action_registry& registry );

	bool building_ask ( action_context& at, bool fresh, action_result& out );

	bool building_build ( action_context& at, const action_values& given, action_result& out );

	bool building_rebuild ( action_context& at, const action_values& given, action_result& out );

}