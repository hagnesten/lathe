#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/actions/actions.h"

namespace workshop {

	void ordering_register ( action_registry& registry );

	bool ordering_reorder ( action_context& at, const action_values& given, action_result& out );

}