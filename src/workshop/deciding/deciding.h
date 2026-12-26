#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "play/minds/minds.h"
#include "workshop/actions/actions.h"
#include "workshop/drafting/drafting.h"

#define DECIDING_NAME_FIRST "new.mind"

namespace workshop {

	struct deciding_sheet {

		stock::text path;
		uint64_t followed = 0;
		uint64_t character = 0;
		int32_t step = 0;

	};

	struct mind_edit {

		stock::text path;
		stock::text before;
		play::mind_tree made;

	};

	extern const draft_kind deciding_draft;

	void deciding_register ( action_registry& registry );

	bool deciding_open ( const char* path, mind_edit& out, stock::text& why );

	bool deciding_keep ( action_context& at, mind_edit& edit, const char* title, action_result& out );

	bool deciding_step ( const mind_edit& edit, const action_values& given, const char* name, int32_t& step, action_result& out );

	int32_t deciding_place ( const play::mind_tree& of, int32_t under, int32_t at );

	bool deciding_fill ( const action_values& given, play::mind_node& into, action_result& out );

	bool deciding_create ( action_context& at, const action_values& given, action_result& out );

	bool deciding_step_add ( action_context& at, const action_values& given, action_result& out );

	bool deciding_step_set ( action_context& at, const action_values& given, action_result& out );

	bool deciding_step_move ( action_context& at, const action_values& given, action_result& out );

	bool deciding_step_remove ( action_context& at, const action_values& given, action_result& out );

	bool deciding_fact_set ( action_context& at, const action_values& given, action_result& out );

	bool deciding_fact_remove ( action_context& at, const action_values& given, action_result& out );

	bool deciding_test_set ( action_context& at, const action_values& given, action_result& out );

	bool deciding_test_remove ( action_context& at, const action_values& given, action_result& out );

	bool deciding_read ( action_context& at, const action_values& given, action_result& out );

	bool deciding_show ( action_context& at, const action_values& given, action_result& out );

}