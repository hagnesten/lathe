#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "workshop/actions/actions.h"
#include "workshop/hiding/hiding.h"

namespace workshop {

	void layering_tags ( const world::world& in, stock::list < int32_t >& out );

	int32_t layering_lookup ( const world::world& in, const stock::text& name );

	stock::text layering_label ( const stock::text& name );

	int32_t layering_count ( const world::world& in, uint32_t scene, int32_t type );

	void layering_members ( const world::world& in, uint32_t scene, int32_t type, stock::list < uint64_t >& out );

	bool layering_toggle ( stock::list < stock::text >& names, const stock::text& name, const char* wanted );

	void layering_register ( action_registry& registry );

	bool layering_find ( action_context& at, const action_values& given, stock::text& name, int32_t& type, action_result& out );

	bool layering_hide ( action_context& at, const action_values& given, action_result& out );

	bool layering_lock ( action_context& at, const action_values& given, action_result& out );

	bool layering_select ( action_context& at, const action_values& given, action_result& out );

}