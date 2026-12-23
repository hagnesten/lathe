#pragma once

#include "workshop/actions/actions.h"

namespace workshop {

	void switching_register ( action_registry& registry );

	bool switching_turn ( action_context& at, const action_values& given, action_result& out );

}