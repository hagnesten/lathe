#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/actions/actions.h"

namespace workshop {

	void parting_register ( action_registry& registry );

	bool parting_list ( action_context& at, const action_values& given, action_result& out );

	bool parting_set ( action_context& at, const action_values& given, action_result& out );

	bool parting_drop ( action_context& at, const action_values& given, action_result& out );

}