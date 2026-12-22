#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/actions/actions.h"
#include "workshop/machining/machining.h"

namespace workshop {

	void choices_register ( action_registry& registry );

	animation::machine_state* choices_open ( const action_values& given, machine_edit& edit, action_result& out );

	int32_t choices_index ( const action_values& given, const animation::machine_state& state, action_result& out );

	bool choices_values ( const action_values& given, const machine_edit& edit, animation::machine_point& into, action_result& out );

	int32_t choices_place ( const action_values& given, const animation::machine_state& state, const animation::machine_point& one );

	bool choices_add ( action_context& at, const action_values& given, action_result& out );

	bool choices_set ( action_context& at, const action_values& given, action_result& out );

	bool choices_remove ( action_context& at, const action_values& given, action_result& out );

}