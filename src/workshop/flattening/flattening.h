#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/actions/actions.h"

#define FLATTENING_STEPS_MOST 8.0

namespace workshop {

	void flattening_register ( action_registry& registry );

	bool flattening_turn ( action_context& at, const action_values& given, action_result& out );

	world::entity flattening_level ( const world::world& in, uint64_t asked, const stock::list < uint64_t >& selection );

	bool flattening_turn_stopped ( action_context& at, world::entity level, int32_t steps, action_result& out );

	bool flattening_hold ( action_context& at, const action_values& given, action_result& out );

	bool flattening_leave ( action_context& at, const action_values& given, action_result& out );

	bool flattening_flat ( action_context& at, const action_values& given, action_result& out );

	bool flattening_depth ( action_context& at, const action_values& given, action_result& out );

}