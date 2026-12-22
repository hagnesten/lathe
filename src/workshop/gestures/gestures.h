#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/actions/actions.h"
#include "workshop/machining/machining.h"
#include "animation/skeletal/gestures/gestures.h"

namespace workshop {

	void gestures_register ( action_registry& registry );

	bool gestures_open ( const action_values& given, machine_edit& edit, int32_t& gesture, action_result& out );

	bool gestures_values ( const machine_edit& edit, const action_values& given, animation::machine_gesture& into, action_result& out );

	bool gestures_section_values ( const action_values& given, animation::machine_gesture& gesture, animation::machine_section& into, action_result& out );

	int32_t gestures_section ( const animation::machine_gesture& gesture, const char* name, action_result& out );

	bool gestures_add ( action_context& at, const action_values& given, action_result& out );

	bool gestures_set ( action_context& at, const action_values& given, action_result& out );

	bool gestures_remove ( action_context& at, const action_values& given, action_result& out );

	bool gestures_section_add ( action_context& at, const action_values& given, action_result& out );

	bool gestures_section_set ( action_context& at, const action_values& given, action_result& out );

	bool gestures_section_remove ( action_context& at, const action_values& given, action_result& out );

	bool gestures_play ( action_context& at, const action_values& given, action_result& out );

}