#pragma once

#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "world/world/world.h"

namespace workshop {

	void items_register ( action_registry& registry );

	bool items_read ( const world::world& in, world::entity one, int32_t type, const world::field_record& field, stock::list < stock::text >& out );

	stock::text items_fresh ( const world::world& in, const world::field_record& field );

	bool items_fresh_key ( const world::world& in, world::entity one, int32_t type, const world::field_record& field, stock::text& out, stock::text& why );

	bool items_given ( const action_values& given, const char* name );

	bool items_place ( const action_values& given, const char* name, int32_t most, int32_t& place, stock::text& why );

	bool items_edit ( const world::world& in, const world::field_record& field, const action_values& given, stock::list < stock::text >& rows, stock::text& why );

	bool items_change ( action_context& at, const action_values& given, action_result& out );

}