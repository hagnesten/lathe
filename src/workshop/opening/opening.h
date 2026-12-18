#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

namespace workshop {

	void opening_register ( action_registry& registry );

	bool opening_scene ( action_context& at, const action_values& given, action_result& out );

}