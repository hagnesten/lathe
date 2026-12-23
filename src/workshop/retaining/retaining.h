#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "workshop/actions/actions.h"

namespace workshop {

	void retaining_register ( action_registry& registry );

	stock::text retaining_words ( const world::world& in );

	bool retaining_list ( action_context& at, const action_values& given, action_result& out );

	bool retaining_drop ( action_context& at, const action_values& given, action_result& out );

	void retaining_drop_from ( document& doc, uint64_t id, const char* type );

}