#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "workshop/journal/journal.h"

#define OVERSEEING_FOLDER "maps/"
#define OVERSEEING_ROOM 1.05
#define OVERSEEING_NEAR 0.01f
#define OVERSEEING_FAR 1.0e7

namespace workshop {

	void overseeing_register ( action_registry& registry );

	bool overseeing_box ( action_context& at, stock::vector3d& least, stock::vector3d& most );

	bool overseeing_make ( action_context& at, const action_values& given, action_result& out );

	void overseeing_clear ( world::world& in );

	bool overseeing_shoot ( action_context& at, uint64_t id, stock::text& path, stock::text& why );

	bool overseeing_draw ( action_context& at, const action_values& given, action_result& out );

}