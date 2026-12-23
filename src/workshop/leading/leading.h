#pragma once

#include "workshop/actions/actions.h"

namespace workshop {

	void leading_register ( action_registry& registry );

	bool leading_follow ( action_context& at, const action_values& given, action_result& out );

}