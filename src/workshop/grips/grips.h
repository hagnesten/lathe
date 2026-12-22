#pragma once

#include "stock/essentials/integers/integers.h"
#include "sdk/lathe/lathe.h"
#include "world/world/world.h"
#include "workshop/actions/actions.h"
#include "workshop/wiring/wiring.h"
#include "animation/skeletal/grips/grips.h"

namespace workshop {

	struct grip_drag {

		uint64_t id = 0;
		int32_t grip = -1;
		double center [ 3 ] = { 0.0, 0.0, 0.0 };
		double grabbed [ 3 ] = { 0.0, 0.0, 0.0 };
		float start [ GRIPS_AXES ] = { 0.0f, 0.0f, 0.0f };
		float value [ GRIPS_AXES ] = { 0.0f, 0.0f, 0.0f };
		lathe::rig_3d posed;
		float from_x = 0.0f;
		float from_y = 0.0f;
		bool moved = false;

	};

	void grips_register ( action_registry& registry );

	int32_t grips_pick ( const wiring_edit& edit, const char* name, action_result& out );

	bool grips_vector ( const action_values& given, const char* name, float* into, action_result& out );

	bool grips_values ( const wiring_edit& edit, const action_values& given, animation::wiring_grip& into, action_result& out );

	bool grips_add ( action_context& at, const action_values& given, action_result& out );

	bool grips_set ( action_context& at, const action_values& given, action_result& out );

	bool grips_remove ( action_context& at, const action_values& given, action_result& out );

	bool grips_begin ( const world::world& in, world::entity one, int32_t grip, grip_drag& out );

	bool grips_drag ( action_context& at, grip_drag& drag, stock::vector3 moved );

	bool grips_end ( action_context& at, const grip_drag& drag, stock::text& said );

}