#pragma once

#include "stock/essentials/integers/integers.h"
#include "animation/skeletal/composing/composing.h"
#include "workshop/actions/actions.h"
#include "workshop/machining/machining.h"

namespace workshop {

	void composing_register ( action_registry& registry );

	bool composing_open ( const action_values& given, machine_edit& out, action_result& result );

	int32_t composing_pick ( const machine_edit& edit, const char* name, action_result& out );

	void composing_from_layers ( animation::machine& made );

	bool composing_values ( machine_edit& edit, const action_values& given, animation::pose_node& into, action_result& out );

	bool composing_input ( machine_edit& edit, const action_values& given, int32_t node, action_result& out );

	bool composing_start ( action_context& at, const action_values& given, action_result& out );

	bool composing_stop ( action_context& at, const action_values& given, action_result& out );

	bool composing_add ( action_context& at, const action_values& given, action_result& out );

	bool composing_set ( action_context& at, const action_values& given, action_result& out );

	bool composing_remove ( action_context& at, const action_values& given, action_result& out );

}