#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"
#include "workshop/actions/actions.h"
#include "workshop/journal/journal.h"
#include "sdk/lathe/lathe.h"

namespace workshop {

	void surveying_register ( action_registry& registry );

	bool surveying_level ( action_context& at, lathe::earth_place& level, lathe::vector3d& origin, action_result& out );

	bool surveying_make ( action_context& at, const action_values& given, action_result& out );

	bool surveying_move ( action_context& at, const action_values& given, action_result& out );

	bool surveying_where ( action_context& at, const action_values& given, action_result& out );

}