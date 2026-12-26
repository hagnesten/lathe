#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "play/proving/proving.h"
#include "workshop/actions/actions.h"
#include "workshop/drafting/drafting.h"

#define PROVING_FOLDER "trials"
#define PROVING_LOOK 1000000000ll

namespace workshop {

	struct proving_sheet {

		stock::list < stock::text > files;
		stock::list < play::proof > proofs;
		int64_t looked = 0;
		stock::text path;
		int32_t step = PROVING_WHOLE;
		play::trial shown;
		stock::text letters;
		stock::text problem;

	};

	struct trial_edit {

		stock::text path;
		stock::text before;
		play::trial made;

	};

	extern const draft_kind proving_draft;

	void proving_register ( action_registry& registry );

	bool proving_open ( const action_values& given, trial_edit& out, stock::text& why );

	bool proving_keep ( action_context& at, trial_edit& edit, const char* title, int32_t step, action_result& out );

	bool proving_which ( const trial_edit& edit, const action_values& given, int32_t& step, action_result& out );

	bool proving_fill ( const action_values& given, play::trial_step& into, action_result& out );

	void proving_files ( const stock::text& root, stock::list < stock::text >& out );

	void proving_wish ( const action_context& at, input::action_map& controls, bool controlled, play::proof_wish& out );

	bool proving_all ( action_context& at, const stock::text& only, stock::list < play::proof >& out, stock::text& why );

	void proving_note ( proving_sheet& sheet, const play::proof& one );

	bool proving_create ( action_context& at, const action_values& given, action_result& out );

	bool proving_set ( action_context& at, const action_values& given, action_result& out );

	bool proving_step_add ( action_context& at, const action_values& given, action_result& out );

	bool proving_step_set ( action_context& at, const action_values& given, action_result& out );

	bool proving_step_remove ( action_context& at, const action_values& given, action_result& out );

	bool proving_read ( action_context& at, const action_values& given, action_result& out );

	bool proving_run ( action_context& at, const action_values& given, action_result& out );

}