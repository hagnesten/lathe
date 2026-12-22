#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/math/vectors/vectors.h"
#include "workshop/actions/actions.h"
#include "animation/skeletal/ragdolls/ragdolls.h"
#include "animation/skeletal/shelf/shelf.h"

#define DOLLS_HOLD_NONE 0
#define DOLLS_HOLD_A 1
#define DOLLS_HOLD_B 2
#define DOLLS_HOLD_RADIUS 3

namespace workshop {

	struct doll_edit {

		const animation::shelf_model* model = nullptr;
		animation::ragdoll_plan plan;
		stock::text path;
		stock::text before;

	};

	struct doll_sheet {

		int32_t joint = -1;
		bool revealing = false;
		bool mirror = true;
		bool trying = false;
		animation::ragdoll_part tried;
		int32_t hold = DOLLS_HOLD_NONE;
		double held [ 3 ] = { 0.0, 0.0, 0.0 };

	};

	void dolls_register ( action_registry& registry );

	const char* dolls_path ( const world::world& in, world::entity one );

	bool dolls_open ( action_context& at, const action_values& given, doll_edit& out, action_result& result );

	bool dolls_store ( action_context& at, doll_edit& edit, const char* title, action_result& out );

	int32_t dolls_find ( const animation::ragdoll_plan& plan, int32_t joint );

	int32_t dolls_part ( const doll_edit& edit, const action_values& given, action_result& out );

	int32_t dolls_partner ( const animation::shelf_model& model, const animation::ragdoll_plan& plan, int32_t part );

	void dolls_mirror ( const animation::shelf_model& model, const animation::ragdoll_part& from, animation::ragdoll_part& into );

	bool dolls_vector ( const action_values& given, const char* name, stock::vector3& into, action_result& out );

	bool dolls_fitted ( const animation::shelf_model& model, int32_t joint, animation::ragdoll_part& into );

	bool dolls_part_set ( action_context& at, const action_values& given, action_result& out );

	bool dolls_part_add ( action_context& at, const action_values& given, action_result& out );

	bool dolls_part_remove ( action_context& at, const action_values& given, action_result& out );

	bool dolls_fit ( action_context& at, const action_values& given, action_result& out );

	bool dolls_read ( action_context& at, const action_values& given, action_result& out );

	bool dolls_show ( action_context& at, const action_values& given, action_result& out );

}