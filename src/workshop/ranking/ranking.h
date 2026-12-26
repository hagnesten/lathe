#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/actions/actions.h"
#include "workshop/journal/journal.h"

#define RANKING_MOST 1000

namespace workshop {

	void ranking_register ( action_registry& registry );

	bool ranking_made ( action_context& at, uint64_t id, bool fine, const char* said, action_result& out );

	bool ranking_make ( action_context& at, const action_values& given, action_result& out );

	bool ranking_push ( action_context& at, const action_values& given, action_result& out );

	bool ranking_break ( action_context& at, const action_values& given, action_result& out );

}