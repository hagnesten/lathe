#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

namespace workshop {

	void opening_register ( action_registry& registry );

	bool opening_scene ( action_context& at, const action_values& given, action_result& out );

	bool opening_project ( action_context& at, const action_values& given, action_result& out );

	bool opening_project_pick ( action_context& at, const action_values& given, action_result& out );

	bool opening_start_page ( action_context& at, const action_values& given, action_result& out );

	bool opening_recent ( action_context& at, const action_values& given, action_result& out );

	bool opening_pin ( action_context& at, const action_values& given, action_result& out );

	bool opening_forget ( action_context& at, const action_values& given, action_result& out );

}