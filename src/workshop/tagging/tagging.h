#pragma once

#include "workshop/actions/actions.h"

namespace workshop {

	void tagging_register ( action_registry& registry );

	bool tagging_make ( action_context& at, const action_values& given, action_result& out );

	bool tagging_drop ( action_context& at, const action_values& given, action_result& out );

	bool tagging_give ( action_context& at, const action_values& given, action_result& out );

	bool tagging_shown ( const project* game, const world::world& in, uint32_t scene, int32_t type );

}