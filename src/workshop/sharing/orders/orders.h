#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/actions/actions.h"
#include "workshop/sharing/session/session.h"

#define ORDERS_HOME ".lathe"
#define ORDERS_NOTE ".lathe/shared"

namespace workshop {

	void orders_register ( action_registry& registry );

	bool orders_ready ( action_context& at, share_opening& how, action_result& out );

	bool orders_start ( action_context& at, const action_values& given, action_result& out );

	bool orders_join ( action_context& at, const action_values& given, action_result& out );

	bool orders_stop ( action_context& at, const action_values& given, action_result& out );

	bool orders_allow ( action_context& at, const action_values& given, action_result& out );

	bool orders_remove ( action_context& at, const action_values& given, action_result& out );

	bool orders_look ( action_context& at, const action_values& given, action_result& out );

	bool orders_follow ( action_context& at, const action_values& given, action_result& out );

	bool orders_status ( action_context& at, const action_values& given, action_result& out );

	bool orders_open ( void* given, const stock::text& file, stock::text& why );

	const char* orders_state ( const share_session& of );

}