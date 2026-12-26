#pragma once

#include "workshop/actions/actions.h"

namespace workshop {

	void modding_register ( action_registry& registry );

	bool modding_make ( action_context& at, const action_values& given, action_result& out );

}