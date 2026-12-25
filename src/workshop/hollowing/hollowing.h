#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "play/carving/carving.h"
#include "workshop/actions/actions.h"

#define HOLLOWING_FORMS 3

namespace workshop {

	extern const char* const hollowing_forms [ HOLLOWING_FORMS ];

	void hollowing_register ( action_registry& registry );

	bool hollowing_kind ( const play::carving_kit& kit, const char* given, uint32_t& kind, action_result& out );

	bool hollowing_edit ( const action_values& given, play::carving_edit& into, action_result& out );

	bool hollowing_tell ( action_context& at, const play::carving_edit& edit, action_result& out );

	bool hollowing_store ( action_context& at, uint64_t id, const play::carving_edit& edit, action_result& out );

	bool hollowing_change ( action_context& at, const action_values& given, bool fills, action_result& out );

	bool hollowing_add ( action_context& at, const action_values& given, action_result& out );

	bool hollowing_carve ( action_context& at, const action_values& given, action_result& out );

	bool hollowing_fill ( action_context& at, const action_values& given, action_result& out );

	bool hollowing_kinds ( action_context& at, const action_values& given, action_result& out );

	bool hollowing_read ( action_context& at, const action_values& given, action_result& out );

}