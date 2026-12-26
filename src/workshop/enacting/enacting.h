#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "play/deeds/deeds.h"
#include "workshop/actions/actions.h"
#include "workshop/drafting/drafting.h"

#define ENACTING_WHOLE -1

namespace workshop {

	struct enacting_sheet {

		stock::text path;
		uint64_t followed = 0;
		uint64_t holder = 0;
		int32_t deed = 0;
		int32_t step = ENACTING_WHOLE;

	};

	struct deed_edit {

		stock::text path;
		stock::text before;
		play::deed_book made;

	};

	extern const draft_kind enacting_draft;

	void enacting_register ( action_registry& registry );

	bool enacting_open ( const action_values& given, deed_edit& out, stock::text& why );

	bool enacting_keep ( action_context& at, deed_edit& edit, const char* title, int32_t deed, int32_t step, action_result& out );

	bool enacting_which ( const deed_edit& edit, const action_values& given, int32_t& deed, action_result& out );

	bool enacting_which_step ( const deed_edit& edit, const action_values& given, int32_t& deed, int32_t& step, action_result& out );

	int32_t enacting_place ( const action_values& given, int32_t count );

	bool enacting_fill ( const action_values& given, play::deed& into, action_result& out );

	bool enacting_fill_step ( const action_values& given, const play::deed_book& of, play::deed_step& into, action_result& out );

	bool enacting_create ( action_context& at, const action_values& given, action_result& out );

	bool enacting_add ( action_context& at, const action_values& given, action_result& out );

	bool enacting_set ( action_context& at, const action_values& given, action_result& out );

	bool enacting_move ( action_context& at, const action_values& given, action_result& out );

	bool enacting_remove ( action_context& at, const action_values& given, action_result& out );

	bool enacting_step_add ( action_context& at, const action_values& given, action_result& out );

	bool enacting_step_set ( action_context& at, const action_values& given, action_result& out );

	bool enacting_step_move ( action_context& at, const action_values& given, action_result& out );

	bool enacting_step_remove ( action_context& at, const action_values& given, action_result& out );

	bool enacting_value_set ( action_context& at, const action_values& given, action_result& out );

	bool enacting_value_remove ( action_context& at, const action_values& given, action_result& out );

	bool enacting_test_set ( action_context& at, const action_values& given, action_result& out );

	bool enacting_test_remove ( action_context& at, const action_values& given, action_result& out );

	bool enacting_read ( action_context& at, const action_values& given, action_result& out );

	bool enacting_show ( action_context& at, const action_values& given, action_result& out );

}