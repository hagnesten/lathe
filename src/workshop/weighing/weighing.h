#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "ship/history/history.h"
#include "workshop/actions/actions.h"

namespace workshop {

	struct weighed_file {

		stock::text path;
		int64_t size = 0;
		int64_t before = 0;
		bool inside = false;
		bool has = true;
		bool had = true;

	};

	struct weighed_state {

		stock::text root;
		int32_t seen = -1;
		int32_t picked = 0;
		int32_t against = -1;
		stock::list < ship::history_place > places;
		ship::history_ship now;
		ship::history_ship before;
		stock::list < weighed_file > files;
		stock::text find;
		stock::text sought;
		stock::text problem;
		uint32_t folded = 0;

	};

	void weighing_register ( action_registry& registry );

	void weighing_refresh ( weighed_state& state, const stock::text& root, int32_t count );

	void weighing_pick ( weighed_state& state, int32_t picked, int32_t against );

	void weighing_list ( const ship::history_ship& now, const ship::history_ship* before, stock::list < weighed_file >& out );

	double weighing_step ( const ship::history_ship& one, const stock::text& name );

	stock::text weighing_named ( const ship::history_place& one, int64_t offset );

	int32_t weighing_before ( const weighed_state& state, int32_t picked );

	stock::text weighing_change ( const weighed_file& one );

	bool weighing_history ( action_context& at, const action_values& given, action_result& out );

}