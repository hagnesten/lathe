#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "physics/takes/takes.h"
#include "workshop/actions/actions.h"

#define REELS_SECONDS_MOST 120.0

namespace workshop {

	void reels_register ( action_registry& registry );

	bool reels_take ( action_context& at, const action_values& given, action_result& out );

	bool reels_run ( const action_context& at, uint64_t id, double seconds, int32_t every, physics::take& out, stock::text& why );

	bool reels_read ( action_context& at, const action_values& given, action_result& out );

	stock::text reels_path ( const world::world& in, world::entity one, const char* asked );

}