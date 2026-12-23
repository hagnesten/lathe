#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "workshop/actions/actions.h"
#include "workshop/drafting/drafting.h"
#include "animation/skeletal/shelf/shelf.h"
#include "animation/skeletal/stances/stances.h"

namespace workshop {

	struct stances_edit {

		stock::text path;
		stock::text before;
		animation::stance_set made;

	};

	extern const draft_kind stances_draft;

	void stances_register ( action_registry& registry );

	bool stances_load ( const char* path, stances_edit& out, stock::text& why );

	bool stances_store ( action_context& at, stances_edit& edit, const char* title, action_result& out );

	int32_t stances_pick ( const stances_edit& edit, const char* name, action_result& out );

	const animation::shelf_model* stances_model ( const action_context& at, const action_values& given, world::entity& one, action_result& out );

	bool stances_clip_pose ( const animation::shelf_model& model, const char* name, float time, animation::pose& out, action_result& result );

	bool stances_shown ( const action_context& at, const action_values& given, animation::stance& into, action_result& out );

	bool stances_create ( action_context& at, const action_values& given, action_result& out );

	bool stances_add ( action_context& at, const action_values& given, action_result& out );

	bool stances_change ( action_context& at, const action_values& given, action_result& out );

	bool stances_take ( action_context& at, const action_values& given, action_result& out );

	bool stances_joint_set ( action_context& at, const action_values& given, action_result& out );

	bool stances_morph_set ( action_context& at, const action_values& given, action_result& out );

	bool stances_remove ( action_context& at, const action_values& given, action_result& out );

	bool stances_weigh ( action_context& at, const action_values& given, action_result& out );

}