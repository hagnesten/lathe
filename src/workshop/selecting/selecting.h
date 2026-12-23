#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/actions/actions.h"

namespace workshop {

	void selecting_register ( action_registry& registry );

	bool selecting_ids ( const action_context& at, const action_values& given, stock::list < uint64_t >& out, action_result& result );

	bool selecting_set ( action_context& at, const action_values& given, action_result& out );

	bool selecting_destroy ( action_context& at, const action_values& given, action_result& out );

	bool selecting_group ( action_context& at, const action_values& given, action_result& out );

	bool selecting_under ( const world::world& in, world::entity one, const stock::list < uint64_t >& chosen );

	stock::text selecting_part ( const stock::text& whole, int32_t part, const stock::text& value );

	bool selecting_field ( action_context& at, const action_values& given, action_result& out );

	bool selecting_nudge ( action_context& at, const action_values& given, action_result& out );

	bool selecting_add ( action_context& at, const action_values& given, action_result& out );

	bool selecting_remove ( action_context& at, const action_values& given, action_result& out );

}