#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/actions/actions.h"

namespace workshop {

	void history_register ( action_registry& registry );

	bool history_go ( action_context& at, const action_values& given, action_result& out );

	bool history_list ( action_context& at, const action_values& given, action_result& out );

}