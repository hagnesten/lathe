#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "models/model/model.h"
#include "sim/voxels/filling/filling.h"
#include "play/carving/carving.h"
#include "workshop/actions/actions.h"

#define HOLLOWING_FORMS 3

namespace workshop {

	struct hollow_shape {

		stock::list < uint8_t > bytes;
		sim::chunk_place cells;
		stock::vector3 middle;
		int32_t open = 0;

	};

	extern const char* const hollowing_forms [ HOLLOWING_FORMS ];

	void hollowing_register ( action_registry& registry );

	bool hollowing_kind ( const play::carving_kit& kit, const char* given, uint32_t& kind, action_result& out );

	bool hollowing_edit ( const action_values& given, play::carving_edit& into, action_result& out );

	bool hollowing_tell ( action_context& at, const play::carving_edit& edit, action_result& out );

	bool hollowing_store ( action_context& at, uint64_t id, const play::carving_edit& edit, action_result& out );

	bool hollowing_change ( action_context& at, const action_values& given, bool fills, action_result& out );

	bool hollowing_add ( action_context& at, const action_values& given, action_result& out );

	int32_t hollowing_nearest ( const sim::matter_kit& kit, const models::model_part& part );

	void hollowing_color ( const float* linear, stock::writer& out );

	int32_t hollowing_kinds_of ( const models::model& shape, stock::writer& out );

	bool hollowing_kinds_make ( const stock::text& root, const char* path, const models::model& shape, bool& wrote, action_result& out );

	bool hollowing_shape ( const models::model& shape, const sim::matter_kit& kit, int32_t kind, float cell, float scale, hollow_shape& out, action_result& told );

	bool hollowing_model ( action_context& at, const action_values& given, action_result& out );

	bool hollowing_carve ( action_context& at, const action_values& given, action_result& out );

	bool hollowing_fill ( action_context& at, const action_values& given, action_result& out );

	bool hollowing_kinds ( action_context& at, const action_values& given, action_result& out );

	bool hollowing_read ( action_context& at, const action_values& given, action_result& out );

}