#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "workshop/actions/actions.h"

namespace workshop {

	void staying_register ( action_registry& registry );

	void staying_gather ( const world::world& in, world::entity top, bool below, stock::group < uint64_t >& known, stock::list < world::entity >& out );

	bool staying_mark ( action_context& at, const action_values& given, action_result& out );

	bool staying_list ( action_context& at, const action_values& given, action_result& out );

	stock::text staying_wrong ( const world::world& in, world::entity one );

}