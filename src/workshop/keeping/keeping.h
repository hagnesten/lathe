#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/journal/journal.h"

namespace workshop {

	struct action_registry;

	struct action_context;

	struct action_values;

	struct action_result;

	struct play_kept {

		uint64_t id = 0;
		stock::text type;

	};

	void keeping_register ( action_registry& registry );

	bool keeping_keep ( action_context& at, const action_values& given, action_result& out );

	int32_t keeping_find ( const stock::list < play_kept >& kept, uint64_t id, const char* type );

	int32_t keeping_apply ( document& doc, const world::world& played, const stock::list < play_kept >& kept, const char* actor );

}