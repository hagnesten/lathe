#pragma once

#include "stock/essentials/integers/integers.h"
#include "sound/mixing/desk/desk.h"
#include "workshop/actions/actions.h"
#include "workshop/mixing/mixing.h"

#define DRIVING_QUIET -60.0f

namespace workshop {

	void driving_register ( action_registry& registry );

	int32_t driving_find ( action_context& at, const action_values& given, mixing_edit& edit, action_result& out );

	bool driving_add ( action_context& at, const action_values& given, action_result& out );

	bool driving_set ( action_context& at, const action_values& given, action_result& out );

	bool driving_point ( action_context& at, const action_values& given, action_result& out );

	bool driving_point_remove ( action_context& at, const action_values& given, action_result& out );

	bool driving_remove ( action_context& at, const action_values& given, action_result& out );

	float driving_now ( const sound::desk& in, const sound::desk_drive& one );

	void driving_follow ( sound::desk_drive& one, sound::drive_by by );

}