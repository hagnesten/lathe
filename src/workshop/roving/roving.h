#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "workshop/drafting/drafting.h"
#include "animation/skeletal/roving/roving.h"

#define ROVE_TRIED 1.4f

namespace workshop {

	struct roving_sheet {

		stock::text path;
		uint64_t followed = 0;
		uint64_t character = 0;
		int32_t clip = -1;
		int32_t frame = -1;
		float tried [ 2 ] = { 0.0f, ROVE_TRIED };
		bool dragging = false;

	};

	struct roving_edit {

		stock::text path;
		stock::text before;
		animation::roving made;

	};

	extern const draft_kind roving_draft;

	void roving_register ( action_registry& registry );

	bool roving_load ( const char* path, roving_edit& out, stock::text& why );

	bool roving_store ( action_context& at, roving_edit& edit, const char* title, action_result& out );

	int32_t roving_clip_pick ( const roving_edit& edit, const char* name, action_result& out );

	void roving_clip_values ( const action_values& given, animation::rove_clip& into );

	void roving_joints_read ( const char* typed, stock::list < stock::text >& out );

	bool roving_create ( action_context& at, const action_values& given, action_result& out );

	bool roving_change ( action_context& at, const action_values& given, action_result& out );

	bool roving_clip_add ( action_context& at, const action_values& given, action_result& out );

	bool roving_clip_set ( action_context& at, const action_values& given, action_result& out );

	bool roving_clip_remove ( action_context& at, const action_values& given, action_result& out );

	bool roving_show ( action_context& at, const action_values& given, action_result& out );

}