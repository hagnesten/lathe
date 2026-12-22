#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "content/settings/ruling/ruling.h"
#include "workshop/actions/actions.h"

namespace workshop {

	void ruling_register ( action_registry& registry );

	bool ruling_folder ( const action_context& at, const action_values& given, stock::text& folder, stock::list < content::import_rule >& rules, stock::text& why );

	bool ruling_place ( const action_values& given, int32_t count, int32_t& place, stock::text& why );

	bool ruling_store ( action_context& at, const stock::text& folder, const stock::list < content::import_rule >& rules, const char* title, stock::text& why );

	stock::text ruling_said ( const content::import_rule& rule );

	bool ruling_list ( action_context& at, const action_values& given, action_result& out );

	bool ruling_set ( action_context& at, const action_values& given, action_result& out );

	bool ruling_drop ( action_context& at, const action_values& given, action_result& out );

}