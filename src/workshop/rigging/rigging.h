#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "animation/skins/skins.h"
#include "workshop/actions/actions.h"

#define RIGGING_BONES_MOST 8
#define RIGGING_FALLOFF 4

namespace workshop {

	void rigging_register ( action_registry& registry );

	double rigging_number ( const action_values& given, const char* name, double fallback );

	bool rigging_ids ( const char* list, stock::list < uint64_t >& out );

	world::entity rigging_entity ( action_context& at, const action_values& given, const char* name, uint64_t& id, action_result& out );

	bool rigging_bone_create ( action_context& at, const action_values& given, action_result& out );

	bool rigging_bone_make ( document& doc, uint64_t parent, const char* name, double x, double y, double angle, double length, uint64_t& id );

	bool rigging_skin_bind ( action_context& at, const action_values& given, action_result& out );

	bool rigging_weights_auto ( action_context& at, const action_values& given, action_result& out );

	bool rigging_weights_make ( document& doc, uint64_t id, uint32_t columns, uint32_t rows, int64_t falloff, stock::text& why );

	bool rigging_shapes_carry ( document& doc, uint64_t id, const animation::skin_data& had, stock::text& why );

	bool rigging_rest ( action_context& at, const action_values& given, action_result& out );

	bool rigging_ik_create ( action_context& at, const action_values& given, action_result& out );

}