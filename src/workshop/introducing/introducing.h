#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "workshop/project/project.h"

#define INTRODUCING_BROWSE "intro_"

namespace workshop {

	void introducing_register ( action_registry& registry );

	int32_t introducing_place ( const project& from, const char* given, stock::text& why );

	bool introducing_list ( action_context& at, const action_values& given, action_result& out );

	bool introducing_set ( action_context& at, const action_values& given, action_result& out );

	bool introducing_drop ( action_context& at, const action_values& given, action_result& out );

}