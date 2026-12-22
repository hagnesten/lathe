#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

#define EQUIPPING_JOINT_KINDS 11

namespace workshop {

	void equipping_register ( action_registry& registry );

	bool equipping_walker ( action_context& at, const action_values& given, action_result& out );

	bool equipping_thrown ( action_context& at, const action_values& given, action_result& out );

	bool equipping_joint ( action_context& at, const action_values& given, action_result& out );

}