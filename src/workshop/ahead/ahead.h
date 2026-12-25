#pragma once

#include "content/holding/holding.h"
#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

#define AHEAD_GROUPS 5
#define AHEAD_FRESH 200000000ll

namespace workshop {

	struct ahead_sheet {

		stock::list < content::held_line > lines;
		stock::text search;
		stock::text picked;
		uint32_t folded = 0;
		int64_t read = 0;
		int64_t first = 0;
		int64_t last = 0;
		int64_t bytes = 0;
		int64_t grace = 0;

	};

	void ahead_read ( ahead_sheet& sheet, int64_t now );

	int32_t ahead_group ( const content::held_line& one );

	const char* ahead_title ( int32_t group );

	stock::text ahead_name ( const stock::text& root, const stock::text& path );

	stock::text ahead_state ( const content::held_line& one, int64_t now, int64_t grace );

	stock::text ahead_wanted ( const content::held_line& one, const stock::text& root );

	bool ahead_files ( action_context& at, const action_values& given, action_result& out );

	void ahead_register ( action_registry& registry );

}