#pragma once

#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "match/trials/trials.h"
#include "workshop/actions/actions.h"

namespace workshop {

	struct testing_state {

		stock::list < match::trial_result > tests;
		stock::list < code::module_entry > modules;
		stock::text problem;
		stock::text search;
		stock::text picked;
		bool only_failed = false;

	};

	struct testing_sum {

		int32_t passed = 0;
		int32_t failed = 0;
		int32_t waiting = 0;
		int64_t took = 0;

	};

	void testing_register ( action_registry& registry );

	void testing_follow ( testing_state& state, const stock::list < code::module_entry >& modules );

	bool testing_ready ( action_context& at, match::trial_wish& wish, stock::text& why );

	bool testing_next ( action_context& at, testing_state& state );

	testing_sum testing_count ( const testing_state& state );

	stock::text testing_said ( const testing_sum& sum );

	const char* testing_state_name ( match::trial_state state );

	stock::text testing_place ( const match::trial_fault& one );

	void testing_write ( const testing_state& state, const stock::text& wanted, stock::writer& out );

	void testing_xml ( const testing_state& state, const char* suite, stock::writer& out );

	void testing_escape ( const stock::text& words, stock::writer& out );

	bool testing_run ( action_context& at, const action_values& given, action_result& out );

	bool testing_stop ( action_context& at, const action_values& given, action_result& out );

	bool testing_list ( action_context& at, const action_values& given, action_result& out );

	bool testing_accept ( action_context& at, const action_values& given, action_result& out );

	bool testing_picture ( action_context& at, const action_values& given, action_result& out );

	const match::trial_picture* testing_pictured ( const testing_state& state, const stock::text& only, const stock::text& title );

	bool testing_report ( action_context& at, const action_values& given, action_result& out );

}