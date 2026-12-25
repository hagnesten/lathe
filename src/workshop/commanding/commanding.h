#pragma once

#include "play/typing/typing.h"
#include "workshop/actions/actions.h"

namespace workshop {

	void commanding_register ( action_registry& registry );

	bool commanding_type ( action_context& at, const action_values& given, action_result& out );

	bool commanding_list ( action_context& at, const action_values& given, action_result& out );

}