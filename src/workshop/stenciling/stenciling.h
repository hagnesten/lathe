#pragma once

#include "workshop/actions/actions.h"

namespace workshop {

	void stenciling_register ( action_registry& registry );

	bool stenciling_cut ( action_context& at, const action_values& given, action_result& out );

}