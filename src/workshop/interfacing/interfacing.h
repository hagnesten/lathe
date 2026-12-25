#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

namespace workshop {

	void interfacing_register ( action_registry& registry );

	bool interfacing_language ( action_context& at, const action_values& given, action_result& out );

	bool interfacing_text_size ( action_context& at, const action_values& given, action_result& out );

}