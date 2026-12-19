#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/actions/actions.h"

namespace workshop {

	void weighting_register ( action_registry& registry );

	bool weighting_mode ( const char* name, int32_t& out );

	const char* weighting_mode_name ( int32_t mode );

	int32_t weighting_dab ( world::world& in, world::entity skin, world::entity bone, double x, double y, float radius, float amount, int32_t mode, stock::text& why );

	bool weighting_brush ( action_context& at, const action_values& given, action_result& out );

	bool weighting_pick ( action_context& at, const action_values& given, action_result& out );

	bool weighting_paint ( action_context& at, const action_values& given, action_result& out );

}