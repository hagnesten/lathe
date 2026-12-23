#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/actions/actions.h"
#include "world/world/world.h"
#include "sim/grains/kinds/kinds.h"

namespace workshop {

	void grains_register ( action_registry& registry );

	world::entity grains_entity ( action_context& at, const action_values& given, action_result& out, uint64_t& id );

	int32_t grains_kind ( const world::world& in, world::entity one, const stock::text& name, action_result& out );

	bool grains_paint ( action_context& at, const action_values& given, action_result& out );

	bool grains_picture ( action_context& at, const action_values& given, action_result& out );

	void grains_match ( const sim::grain_kit& kit, const uint8_t* rgba, int32_t width, int32_t height, stock::list < uint8_t >& kinds );

	bool grains_kinds ( action_context& at, const action_values& given, action_result& out );

	bool grains_brush ( action_context& at, const action_values& given, action_result& out );

	bool grains_pick ( action_context& at, const action_values& given, action_result& out );

}