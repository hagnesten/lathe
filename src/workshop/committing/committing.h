#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "workshop/versioning/versioning.h"

namespace workshop {

	void committing_register ( action_registry& registry );

	changes_state* committing_state ( action_context& at, changes_state& local, action_result& out, int64_t wait = VERSIONING_WAIT );

	bool committing_steps ( action_context& at, const stock::list < stock::list < stock::text > >& steps, const char* doing, const char* done, action_result& out );

	bool committing_status ( action_context& at, const action_values& given, action_result& out );

	bool committing_stage ( action_context& at, const action_values& given, action_result& out );

	bool committing_unstage ( action_context& at, const action_values& given, action_result& out );

	bool committing_commit ( action_context& at, const action_values& given, action_result& out );

	bool committing_push ( action_context& at, const action_values& given, action_result& out );

	bool committing_pull ( action_context& at, const action_values& given, action_result& out );

	bool committing_fetch ( action_context& at, const action_values& given, action_result& out );

	bool committing_init ( action_context& at, const action_values& given, action_result& out );

}